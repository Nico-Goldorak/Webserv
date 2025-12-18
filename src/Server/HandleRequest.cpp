
#include "../../inc/Server/TCPserver.hpp"
#include "../../inc/utils/utils.hpp"

static std::string reasonPhrase(int status)
{
    switch (status) {
        case 200: return "OK";
        case 301: return "Moved Permanently";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        default:  return "OK";
    }
}

static bool isAutoindexOn(const Block *loc, const Block *srv)
{
    const key *k = NULL;
    if (loc) {
        k = findKey(*loc, "autoindex");
        if (k && !k->values.empty())
            return (k->values[0] == "on" || k->values[0] == "true" || k->values[0] == "1");
    }
    if (srv) {
        k = findKey(*srv, "autoindex");
        if (k && !k->values.empty())
            return (k->values[0] == "on" || k->values[0] == "true" || k->values[0] == "1");
    }
    return false;
}

static std::string getIndexFile(const Block *loc, const Block *srv)
{
    const key *k = NULL;

    if (loc) {
        k = findKey(*loc, "index");
        if (k && !k->values.empty())
            return k->values[0];
    }
    if (srv) {
        k = findKey(*srv, "index");
        if (k && !k->values.empty())
            return k->values[0];
    }
    // fallback
    return "index.html";
}

static void sendSimpleResponse(Client &client, int status, const std::string &body,
                               const std::string &contentType,
                               const std::string &extraHeaders)
{
    std::string header =
        "HTTP/1.1 " + intToStr(status) + " " + reasonPhrase(status) + "\r\n"
        "Content-Length: " + intToStr((int)body.size()) + "\r\n"
        "Content-Type: " + contentType + "\r\n"
        "Connection: close\r\n" +
        extraHeaders +
        "\r\n";

    client.sendBuffer = header + body;
    client.wantWrite = true;
    client.state = SEND_RESPONSE;
}

static void sendRedirect(Client &client, const std::string &location)
{
    std::string body = "<html><body>Moved to <a href=\"" + location + "\">" + location + "</a></body></html>";
    std::string extra = "Location: " + location + "\r\n";
    sendSimpleResponse(client, 301, body, "text/html", extra);
}

static std::string htmlEscape(const std::string &s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '&') out += "&amp;";
        else if (s[i] == '<') out += "&lt;";
        else if (s[i] == '>') out += "&gt;";
        else if (s[i] == '"') out += "&quot;";
        else out += s[i];
    }
    return out;
}

static void generateAutoindex(Client &client, const std::string &fsDirPath, const std::string &urlPathWithSlash)
{
    DIR *dir = opendir(fsDirPath.c_str());
    if (!dir) {
        client.wantWrite = true;
        client.state = SEND_RESPONSE;
        // generateErrorResponse gere
        return;
    }

    std::vector<std::string> entries;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL)
    {
        std::string name = ent->d_name;
        if (name == ".")
            continue;
        entries.push_back(name);
    }
    closedir(dir);

    std::sort(entries.begin(), entries.end());

    std::string body;
    body += "<html><head><title>Index of " + htmlEscape(urlPathWithSlash) + "</title></head><body>";
    body += "<h1>Index of " + htmlEscape(urlPathWithSlash) + "</h1><ul>";

    // Parent link (optionnel mais pratique)
    //if (urlPathWithSlash != "/")
    //    body += "<li><a href=\"../\">../</a></li>";

    for (size_t i = 0; i < entries.size(); ++i)
    {
        std::string name = entries[i];
        std::string href = urlPathWithSlash + name;

        // Si c’est un dossier, ajouter "/"
        struct stat st;
        std::string full = fsDirPath;
        if (!full.empty() && full[full.size() - 1] != '/')
            full += "/";
        full += name;

        if (stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
            href += "/";

        body += "<li><a href=\"" + htmlEscape(href) + "\">" + htmlEscape(name) + "</a></li>";
    }

    body += "</ul></body></html>";

    sendSimpleResponse(client, 200, body, "text/html", "");
}

void TCPserver::handleRequest(Client &client)
{
    // Split target -> path + query
    std::string target = client.request.target;
    std::string pathOnly = target;
    std::string queryString;

    size_t qpos = target.find('?');
    if (qpos != std::string::npos) {
        pathOnly = target.substr(0, qpos);
        queryString = target.substr(qpos + 1);
    }
    if (pathOnly.empty())
        pathOnly = "/";

    // mini sécurité: empêcher ../ (path traversal simple)
    if (pathOnly.find("..") != std::string::npos) {
        generateErrorResponse(client, 403);
        return;
    }

    // -----------------------------
    // 1) Choisir server block
    // -----------------------------
    if (!client.serverBlock)
        client.serverBlock = chooseServerBlock(client);
    if (!client.serverBlock) {
        generateErrorResponse(client, 500);
        return;
    }

    // -----------------------------
    // 2) Choisir location (sur le PATH, pas sur query)
    // -----------------------------
    client.locationBlock = findLocationBlock(*client.serverBlock, pathOnly);
    if (!client.locationBlock)
        client.locationBlock = client.serverBlock;

    // -----------------------------
    // 3) Méthode autorisée ?
    // -----------------------------
    if (!isMethodAllowed(client)) {
        generateErrorResponse(client, 405);
        return;
    }

    // -----------------------------
    // 4) Root
    // -----------------------------
    std::string root = getRoot(client);
    if (root.empty()) {
        generateErrorResponse(client, 500);
        return;
    }

    // -----------------------------
    // 5) Construire chemin FS depuis pathOnly
    // -----------------------------
    std::string fullPath = buildFullPath(pathOnly, root);

    // -----------------------------
    // 6) stat()
    // -----------------------------
    struct stat st;
    if (stat(fullPath.c_str(), &st) < 0) {
        generateErrorResponse(client, 404);
        return;
    }

    // -----------------------------
    // 7) Si directory: redirect + index/autoindex
    // -----------------------------
    if (S_ISDIR(st.st_mode))
    {
        // 7.1) Si URL ne finit pas par '/', on redirect (comportement “browser-friendly”)
        if (pathOnly[pathOnly.size() - 1] != '/')
        {
            std::string location = pathOnly + "/";
            if (!queryString.empty())
                location += "?" + queryString;
            sendRedirect(client, location);
            return;
        }

        // 7.2) Tenter index
        std::string indexFile = getIndexFile(client.locationBlock, client.serverBlock);

        std::string indexPath = fullPath;
        if (!indexPath.empty() && indexPath[indexPath.size() - 1] != '/')
            indexPath += "/";
        indexPath += indexFile;

        struct stat stIndex;
        if (stat(indexPath.c_str(), &stIndex) == 0 && !S_ISDIR(stIndex.st_mode))
        {
            // servir le fichier index via GET (binaire + content-type -> handleGET amélioré)
            if (client.request.method == "GET") {
                handleGET(client, indexPath);
                return;
            }
            // si quelqu’un fait POST/DELETE sur un directory
            generateErrorResponse(client, 403);
            return;
        }

        // sinon autoindex si activé
        if (isAutoindexOn(client.locationBlock, client.serverBlock))
        {
            generateAutoindex(client, fullPath, pathOnly);
            return;
        }

        generateErrorResponse(client, 403);
        return;
    }

    // -----------------------------
    // 8) Dispatch méthode
    // -----------------------------
    const std::string &method = client.request.method;

    if (method == "GET") {
        handleGET(client, fullPath);
        return;
    }
    else if (method == "POST") {
        handlePOST(client, fullPath);
        return;
    }
    else if (method == "DELETE") {
        handleDELETE(client, fullPath);
        return;
    }

    generateErrorResponse(client, 501);
}

