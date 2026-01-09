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
