# WARP.md

This file provides guidance to WARP (warp.dev) when working with code in this repository.

## Commands and workflows

### Build
- Build the main server binary:
  - `make` or `make all` → builds the `webserv` executable into the repo root.
- Rebuild from scratch:
  - `make re` → runs `fclean` then `all`.

Build details (from `Makefile`):
- Compiler: `c++`
- Flags: `-Wall -Wextra -Werror -std=c++98 -pedantic`
- Include paths: `inc/` and project root
- Object files are written under `obj/` mirroring the `src/` tree.

### Run
- Run with the default config:
  - `./webserv` (after `make`)
- Run with an explicit config file:
  - `./webserv path/to/file.conf`

The default config path is `./config/config.conf` (see `DEFAULT_CONFIG_PATH` in `inc/config/Config.hpp`).

### Cleaning build artifacts
- Remove object files: `make clean`
- Remove objects and binary: `make fclean`

### Tests
There is no integrated test framework in this repository.

For manual experiments, `test.cpp` is a standalone example TCP server and is **not** part of the `Makefile` build. To compile and run it with the same flags used by the project:
- `c++ -Wall -Wextra -Werror -std=c++98 -pedantic test.cpp -o test && ./test`

## High-level architecture

### Directory layout
- `src/` – C++ source files
  - `src/config/` – configuration parsing logic
  - `src/TCPserver/` – TCP server socket setup helper
  - `src/utils/` – small reusable utilities (string/int conversions)
- `inc/` – public headers for the above modules, mirroring the `src/` structure
- `config/` – runtime configuration files (not C++ headers)
- `obj/` – build artifacts (created on demand by `make`)

The project is written for C++98 and uses a traditional 42-style layout (headers under `inc/`, sources under `src/`).

### Config system

**Key types and structures**
- `inc/config/Config.hpp` defines:
  - `struct keys` – represents a directive line inside a block:
    - `name` – directive name (e.g. `listen`, `host`, `root`)
    - `values` – directive arguments as strings
  - `struct Block` – represents a hierarchical configuration block:
    - `name` – block type (e.g. `server`, `location`)
    - `paths` – arguments after the block name (e.g. path for `location`)
    - `keys` – list of `keys` (directives) inside the block
    - `childs` – nested `Block`s (e.g. `location` blocks inside a `server` block)
  - `class Config` – owns the parsed configuration:
    - `_servers` – top-level `server` blocks
    - `_listeningPorts` – `int` ports accumulated from `listen` directives
    - `_hosts` – host strings accumulated from `host` directives

Public API:
- `Config(const std::string filename)` – parses a `.conf` file on construction.
- `std::vector<int> getListeningPorts() const` – ports extracted from `listen` directives.
- `std::vector<std::string> getHost() const` – hosts extracted from `host` directives.
- `std::vector<Block> getServer() const` – full server block tree (for more advanced routing/HTTP logic you may add later).

**Parsing flow** (see `src/config/Config.cpp`):
- `Config::Config` constructor:
  - Calls `isConfigFileValid(filename)` (in `ConfigChecks.cpp`) to enforce a `.conf` extension.
  - Calls `parseConfig(filename)` to read and parse the file.
- `parseConfig`:
  - Reads the entire config file into a `std::string`.
  - Calls `tokenization(content)` to split into tokens while:
    - Skipping whitespace.
    - Skipping `#` comments until end-of-line.
    - Emitting single-character tokens for `{`, `}`, and `;`.
  - Walks the token list and expects repeated `server` blocks:
    - On `"server"`, calls `parseBlock(tokens, pos)` and pushes the result into `_servers`.
- `parseBlock`:
  - Builds a `Block` for the current position:
    - Collects block name and any following path tokens into `paths` until `{`.
    - Recursively parses nested `server` or `location` blocks into `childs`.
    - Parses non-block directives via `parseKeys`.
  - Expects proper `{` / `}` balancing and throws `std::runtime_error` on errors.
- `parseKeys`:
  - Creates a `keys` instance for a directive line until `;`.
  - For specific directive names, it updates internal Config state:
    - `listen` → converts each value to `int` via `strToInt` and appends to `_listeningPorts`.
    - `host` → appends values to `_hosts`.
  - All values are also stored in `keys.values` for later, more detailed handling.

**Config helpers**
- `Config::isConfigFileValid` (in `ConfigChecks.cpp`) – checks `*.conf` extension.
- `Config::checkDuplicatePort` – scaffolding for duplicate port detection, currently only accumulates duplicates into a string and is not yet wired to throw/report.
- `utils_transform.cpp` (`inc/utils/utils.hpp`):
  - `int strToInt(const std::string &)` – safe string→int conversion; throws if parsing fails.
  - `std::string intToStr(const int &)` – `int`→string utility.

**Runtime usage**
- The default configuration file is `config/config.conf` and contains `server` + `location` directives.
- Typical usage pattern (see `src/main.cpp`):
  - Decide the config path from CLI arguments.
  - Construct `Config config(config_path);` inside a `try`/`catch`.
  - Use `config.getListeningPorts()` and `config.getHost()` to drive networking setup.

When extending config semantics (e.g., adding new directives), update:
- `parseKeys` to recognize and store the directive.
- Internal fields or structures in `Config` to hold the parsed values.
- Any networking/HTTP logic that should consume the new configuration.

### Networking / server layer

There are two main entry points for networking code:

1. **Current `main` demo** (`src/main.cpp`)
   - Resolves the config path:
     - No args → uses `DEFAULT_CONFIG_PATH`.
     - One arg → uses that argument as the config file.
     - More than one arg → prints an error and exits.
   - Constructs `Config config(config_path);`.
   - Demonstrates a very simple blocking server using only the first listening port:
     - Creates a single `socket(AF_INET, SOCK_STREAM, 0)`.
     - Binds to `INADDR_ANY` on `config.getListeningPorts()[0]`.
     - Calls `listen(serverSocket, 5)`.
     - `accept`s a single client and `recv`s up to 1024 bytes, then prints the message.
   - This is a minimal proof-of-concept; any full HTTP server logic or multi-client support will need to replace/extend this.

2. **`TCPserver` helper** (`inc/TCPserver/TCPserver.hpp`, `src/TCPserver/TCPserver.cpp`)
   - Declares `int setup_serverSocket(const Config &config);`.
   - Implementation (`TCPserver.cpp`) currently:
     - Iterates over `config.getListeningPorts()`.
     - For each port:
       - Creates a TCP socket.
       - Sets `SO_REUSEADDR`.
       - Binds to `INADDR_ANY` on that port.
       - Calls `listen(..., SOMAXCONN)`.
       - Marks the socket non-blocking with `fcntl(..., O_NONBLOCK)`.
     - Logs errors to `std::cerr` but does **not** yet track or return the created sockets.
   - `setup_serverSocket` is not yet used in `main.cpp` and its return value is undefined (no `return` statement): if you adopt it, you should fix the signature/implementation to expose the listening FDs (e.g. return a `std::vector<int>` or store them in a server class).

3. **`test.cpp` standalone server**
   - Implements a more complete multi-client TCP server using `select(2)` for I/O multiplexing.
   - Maintains a `clientDetails` struct and a `std::vector<int> clientList` of connected clients.
   - Demonstrates accepting new clients and reading messages in a loop.
   - This file is purely illustrative and not integrated into the `webserv` binary, but it is a useful reference if you plan to implement a real event loop or `select`/`poll`/`epoll`-based server around the configuration system.

### Design notes for future work

- The project is at an early stage: configuration parsing is more advanced than the networking layer, which is still mostly demonstrative.
- Before building a full HTTP server, expect to:
  - Reconcile `main.cpp` with `TCPserver::setup_serverSocket` so configuration-driven ports are used consistently.
  - Decide how to represent and manage listening sockets (e.g. a dedicated `Server`/`EventLoop` class holding FDs and using `select`, `poll`, or `kqueue`/`epoll`).
  - Extend `Block`/`keys` usage to encode HTTP-specific settings (root, index, methods, error pages, etc.) and wire them into request handling.
- Keep new code C++98-compatible and consistent with existing include paths and style.
