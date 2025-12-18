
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

    return "";
}

std::string TCPserver::buildFullPath(const std::string &requestPath, const std::string &root) const
{
    std::string path = requestPath;

    if (path.size() > 1 && path[0] == '/')
        path = path.substr(1);

    std::string full = root;
    if (!full.empty() && full[full.size() - 1] != '/')
        full += "/";

    full += path;
    return full;
}
