
#include "../../inc/Server/TCPserver.hpp"
#include "../../inc/Server/TCPserver.hpp"

std::string TCPserver::getRoot(const Client &client) const
{
    const key *k;

    k = findKey(*client.locationBlock, "root");
    if (k && !k->values.empty())
        return k->values[0];

    k = findKey(*client.serverBlock, "root");
    if (k && !k->values.empty())
        return k->values[0];

	//throw error ?
    return "";
}

std::string TCPserver::buildFullPath(const std::string &requestPath, const std::string &root) const
{
    // 1) Sécurité inutile
    std::string path = requestPath;
    size_t qpos = path.find('?');
    if (qpos != std::string::npos)
        path = path.substr(0, qpos);

    // path vide -> "/"
    if (path.empty())
        path = "/";

    // bloquer path traversal simple (recommandé)
    if (path.find("..") != std::string::npos)
        return ""; // handleRequest traitera root vide => 500/403

    // enlever tous les '/' au début pour concat root + "/" + path proprement
    while (!path.empty() && path[0] == '/')
        path.erase(0, 1);

    // s’assurer que root finit par '/'
    std::string full = root;
    if (!full.empty() && full[full.size() - 1] != '/')
        full += "/";

    // si path était "/" -> après strip, path == "" -> on retourne root (avec / final)
    if (!path.empty())
        full += path;

    return full;
}

