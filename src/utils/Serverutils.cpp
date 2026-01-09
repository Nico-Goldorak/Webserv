#include "../../inc/Server/TCPserver.hpp"
#include "../../inc/utils/utils.hpp"

std::string getRoot(const Client &client) {
    const key *k = NULL;

    if (client.locationBlock) {
        k = findKey(*client.locationBlock, "root");
        if (k && !k->values.empty())
            return k->values[0];
    }
    if (client.serverBlock) {
        k = findKey(*client.serverBlock, "root");
        if (k && !k->values.empty())
            return k->values[0];
    }
    return "";
}

std::string reasonPhrase(int status) {
    switch (status) {
    case 200:
        return "OK";
    case 201:
        return "Created";
    case 301:
        return "Moved Permanently";
    case 400:
        return "Bad Request";
    case 403:
        return "Forbidden";
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    case 413:
        return "Payload Too Large";
    case 500:
        return "Internal Server Error";
    case 501:
        return "Not Implemented";
    default:
        return "Error";
    }
}
