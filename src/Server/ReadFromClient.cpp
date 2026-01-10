
#include "../../inc/Server/TCPserver.hpp"
#include "../../inc/temp.hpp" // header miteux ?
#include "../../inc/config/Config.hpp"

static std::string trim(const std::string &s) {
  size_t b = 0;
  while (b < s.size() && (s[b] == ' ' || s[b] == '\t')) b++;
  size_t e = s.size();
  while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t')) e--;
  return s.substr(b, e - b);
}

static std::string toLower(std::string s) {
  for (size_t i = 0; i < s.size(); ++i)
    s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
  return s;
}



// strict parse size_t from decimal string, returns false on error/overflow
static bool parseSizeTDec(const std::string &s, size_t &out) {
  if (s.empty()) return false;
  size_t v = 0;
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] < '0' || s[i] > '9') return false;
    size_t digit = static_cast<size_t>(s[i] - '0');
    // overflow check: v*10 + digit
    if (v > (static_cast<size_t>(-1) - digit) / 10) return false;
    v = v * 10 + digit;
  }
  out = v;
  return true;
}

// parse hex chunk size line (can contain extensions "1a;foo=bar")
// returns false on invalid
static bool parseChunkSizeHex(const std::string &line, size_t &out) {
  size_t i = 0;
  while (i < line.size() && line[i] != ';') i++;
  std::string hexPart = trim(line.substr(0, i));
  if (hexPart.empty()) return false;

  size_t v = 0;
  for (size_t k = 0; k < hexPart.size(); ++k) {
    char c = hexPart[k];
    size_t d;
    if (c >= '0' && c <= '9') d = static_cast<size_t>(c - '0');
    else if (c >= 'a' && c <= 'f') d = static_cast<size_t>(10 + (c - 'a'));
    else if (c >= 'A' && c <= 'F') d = static_cast<size_t>(10 + (c - 'A'));
    else return false;

    // overflow check: v*16 + d
    if (v > (static_cast<size_t>(-1) - d) / 16) return false;
    v = v * 16 + d;
  }

  out = v;
  return true;
}

// chunk parsing states stored in chunkBytesRemaining (no extra bool needed)
static const size_t CHUNK_EXPECT_SIZE = static_cast<size_t>(-1);
static const size_t CHUNK_EXPECT_CRLF = static_cast<size_t>(-2);

// ------------------ parsing headers ------------------

void TCPserver::parseRequestLineAndHeaders(Client &client, const std::string &headersPart) {
  std::istringstream stream(headersPart);
  std::string line;

  // request line
  if (!std::getline(stream, line)) {
    generateErrorResponse(client, 400);
    client.wantRead = false;
    return;
  }
  if (!line.empty() && line[line.size() - 1] == '\r')
    line.erase(line.size() - 1);

  std::istringstream rl(line);
  if (!(rl >> client.request.method >> client.request.target >> client.request.version)) {
    generateErrorResponse(client, 400);
    client.wantRead = false;
    return;
  }

  // derive path + query_string ONCE
  client.request.path = client.request.target;
  client.request.query_string.clear();
  size_t q = client.request.target.find('?');
  if (q != std::string::npos) {
    client.request.path = client.request.target.substr(0, q);
    client.request.query_string = client.request.target.substr(q + 1);
  }
  if (client.request.path.empty())
    client.request.path = "/";

  // defaults
  client.bodyExpected = static_cast<size_t>(-1); // sentinel "no Content-Length seen"
  client.chunked = false;
  client.chunkBytesRemaining = 0;

  // headers
  while (std::getline(stream, line)) {
    if (!line.empty() && line[line.size() - 1] == '\r')
      line.erase(line.size() - 1);
    if (line.empty())
      break;

    size_t colon = line.find(':');
    if (colon == std::string::npos)
      continue;

    std::string key = trim(line.substr(0, colon));
    std::string value = trim(line.substr(colon + 1));

    client.request.headers[key] = value;

    // Content-Length
    if (toLower(key) == "content-length") {
      size_t v;
      if (!parseSizeTDec(value, v)) {
        generateErrorResponse(client, 400);
        client.wantRead = false;
        return;
      }
      client.bodyExpected = v;
    }

    // Transfer-Encoding
    if (toLower(key) == "transfer-encoding") {
      std::string lv = toLower(value);
      if (lv.find("chunked") != std::string::npos) {
        client.chunked = true;
        client.chunkBytesRemaining = CHUNK_EXPECT_SIZE;
      }
    }
  }

  // If chunked, ignore Content-Length for body framing
  if (client.chunked) {
    client.bodyExpected = static_cast<size_t>(-1); // "unknown length"
  }
}

// ------------------ chunked decoding ------------------

void TCPserver::readChunkedBody(Client &client) {
  // locationBlock/serverBlock must already be set here
  const size_t maxBody = getMaxBodySizeFromConfig(client.locationBlock, client.serverBlock);

  while (true) {
    // 1) expecting a new chunk size line
    if (client.chunkBytesRemaining == CHUNK_EXPECT_SIZE) {
      size_t eol = client.recvBuffer.find("\r\n");
      if (eol == std::string::npos)
        return; // need more data

      std::string sizeLine = client.recvBuffer.substr(0, eol);
      client.recvBuffer.erase(0, eol + 2);

      size_t chunkSize;
      if (!parseChunkSizeHex(sizeLine, chunkSize)) {
        generateErrorResponse(client, 400);
        client.wantRead = false;
        return;
      }

      if (chunkSize == 0) {
        // trailers end with \r\n\r\n, or can be empty => immediate \r\n
        if (client.recvBuffer.size() >= 2 &&
            client.recvBuffer[0] == '\r' && client.recvBuffer[1] == '\n') {
          client.recvBuffer.erase(0, 2);
          client.request.bodyComplete = true;
          return;
        }
        size_t endTrailers = client.recvBuffer.find("\r\n\r\n");
        if (endTrailers == std::string::npos)
          return; // need more
        client.recvBuffer.erase(0, endTrailers + 4);
        client.request.bodyComplete = true;
        return;
      }

      client.chunkBytesRemaining = chunkSize;
      continue;
    }

    // 2) expecting the CRLF after chunk data
    if (client.chunkBytesRemaining == CHUNK_EXPECT_CRLF) {
      if (client.recvBuffer.size() < 2)
        return;
      if (!(client.recvBuffer[0] == '\r' && client.recvBuffer[1] == '\n')) {
        generateErrorResponse(client, 400);
        client.wantRead = false;
        return;
      }
      client.recvBuffer.erase(0, 2);
      client.chunkBytesRemaining = CHUNK_EXPECT_SIZE;
      continue;
    }

    // 3) reading chunk data bytesRemaining
    if (client.chunkBytesRemaining > 0) {
      if (client.recvBuffer.empty())
        return;

      size_t take = client.recvBuffer.size();
      if (take > client.chunkBytesRemaining)
        take = client.chunkBytesRemaining;

      client.request.body.append(client.recvBuffer, 0, take);
      client.recvBuffer.erase(0, take);
      client.chunkBytesRemaining -= take;

      // enforce max_body_size while decoding
      if (client.request.body.size() > maxBody) {
        generateErrorResponse(client, 413);
        client.wantRead = false;
        return;
      }

      if (client.chunkBytesRemaining == 0) {
        client.chunkBytesRemaining = CHUNK_EXPECT_CRLF;
        continue;
      }

      return; // need more data
    }

    // shouldn't happen, but avoid infinite loop
    client.chunkBytesRemaining = CHUNK_EXPECT_SIZE;
  }
}

// ------------------ main recv loop ------------------

void TCPserver::ReadfromClient(Client &client) {
  char buffer[4096];
  ssize_t bytes = recv(client.fd, buffer, sizeof(buffer), 0);

  client.lastActivity = time(NULL);

  if (bytes == 0) {
    client.state = CLOSE_CONNECTION;
    client.wantRead = false;
    return;
  }
  if (bytes < 0)
    return;

  client.recvBuffer.append(buffer, static_cast<size_t>(bytes));

  // -------- HEADERS PHASE --------
  if (!client.request.headersComplete) {
    size_t pos = client.recvBuffer.find("\r\n\r\n");
    if (pos == std::string::npos)
      return;

    // reset request data for this request
    client.request.headers.clear();
    client.request.method.clear();
    client.request.target.clear();
    client.request.version.clear();
    client.request.path.clear();
    client.request.query_string.clear();
    client.request.body.clear();
    client.request.bodyComplete = false;

    client.bodyReceived = 0;
    client.bodyExpected = static_cast<size_t>(-1);
    client.chunked = false;
    client.chunkBytesRemaining = 0;

    // IMPORTANT: re-select server/location per request (safer)
    client.serverBlock = NULL;
    client.locationBlock = NULL;

    std::string headersPart = client.recvBuffer.substr(0, pos);
    parseRequestLineAndHeaders(client, headersPart);

    if (client.state == SEND_RESPONSE) { // generateErrorResponse already filled sendBuffer
      client.wantRead = false;
      client.wantWrite = true;
      return;
    }

    // choose server + location (we now know Host + request.path)
    client.serverBlock = chooseServerBlock(client);
    if (!client.serverBlock) {
      generateErrorResponse(client, 500);
      client.wantRead = false;
      client.wantWrite = true;
      return;
    }
    client.locationBlock = findLocationBlock(*client.serverBlock, client.request.path);
    if (!client.locationBlock)
      client.locationBlock = client.serverBlock;

    // drop headers from buffer
    client.recvBuffer.erase(0, pos + 4);
    client.request.headersComplete = true;

    // framing rules:
    const bool isPost = (client.request.method == "POST");

    // If POST and neither Content-Length nor chunked => reject
    if (isPost && !client.chunked && client.bodyExpected == static_cast<size_t>(-1)) {
      generateErrorResponse(client, 400); // (or 411 if you want)
      client.wantRead = false;
      client.wantWrite = true;
      return;
    }

    // If Content-Length present: early max body check
    if (isPost && !client.chunked && client.bodyExpected != static_cast<size_t>(-1)) {
      size_t maxBody = getMaxBodySizeFromConfig(client.locationBlock, client.serverBlock);
      if (client.bodyExpected > maxBody) {
        generateErrorResponse(client, 413);
        client.wantRead = false;
        client.wantWrite = true;
        return;
      }
      if (client.bodyExpected == 0) {
        client.request.bodyComplete = true;
        client.state = HANDLE_REQUEST;
        client.wantRead = false;
        return;
      }
    }

    // If chunked, try decode immediately (maybe body bytes already in recvBuffer)
    if (client.chunked) {
      readChunkedBody(client);
      if (client.state == SEND_RESPONSE) {
        client.wantRead = false;
        client.wantWrite = true;
        return;
      }
      if (client.request.bodyComplete) {
        client.state = HANDLE_REQUEST;
        client.wantRead = false;
        return;
      }
      return; // need more body data
    }

    // If no body for this request (GET/DELETE typical)
    if (!isPost && client.bodyExpected == static_cast<size_t>(-1)) {
      client.request.bodyComplete = true;
      client.state = HANDLE_REQUEST;
      client.wantRead = false;
      return;
    }
  }

  // -------- BODY PHASE (Content-Length only here) --------
  if (!client.request.bodyComplete && !client.chunked) {
    if (client.bodyExpected == static_cast<size_t>(-1)) {
      // no framing => shouldn't happen due to checks above
      generateErrorResponse(client, 400);
      client.wantRead = false;
      client.wantWrite = true;
      return;
    }

    size_t remaining = 0;
    if (client.bodyExpected > client.bodyReceived)
      remaining = client.bodyExpected - client.bodyReceived;

    size_t take = client.recvBuffer.size();
    if (take > remaining)
      take = remaining;

    client.request.body.append(client.recvBuffer, 0, take);
    client.bodyReceived += take;
    client.recvBuffer.erase(0, take);

    if (client.bodyReceived >= client.bodyExpected) {
      client.request.bodyComplete = true;
      client.state = HANDLE_REQUEST;
      client.wantRead = false;
      return;
    }
  }

  // -------- BODY PHASE (chunked) --------
  if (!client.request.bodyComplete && client.chunked) {
    readChunkedBody(client);
    if (client.state == SEND_RESPONSE) {
      client.wantRead = false;
      client.wantWrite = true;
      return;
    }
    if (client.request.bodyComplete) {
      client.state = HANDLE_REQUEST;
      client.wantRead = false;
      return;
    }
  }
}

