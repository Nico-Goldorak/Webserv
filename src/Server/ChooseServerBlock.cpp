
#include "../../inc/Server/TCPserver.hpp"
#include "../../inc/temp.hpp" // header miteux ?

const Block* TCPserver::chooseServerBlock(Client &client)
{
    // retrouver le listener correspondant au client
    const Listener *lst = NULL;

    for (size_t i = 0; i < _listeners.size(); i++)
    {
        if (_listeners[i].fd == client.listenerFd)
        {
            lst = &_listeners[i];
            break;
        }
    }

    // Sécurité : si aucun listener trouvé (ne devrait pas arriver)
    if (!lst || lst->servers.empty())
        return NULL;

    // si un seul server block -> pas besoin de chercher
    if (lst->servers.size() == 1)
        return lst->servers[0];

    // sinon -> chercher selon Host:
    std::map<std::string, std::string>::iterator it;
    it = client.request.headers.find("Host");
    if (it != client.request.headers.end())
    {
        std::string hostHeader = it->second; // first == 'Host' et second == par ex: 'siteA.com'

        // NGINX : match exact du server_name
        for (size_t i = 0; i < lst->servers.size(); ++i)
        {
            const Block *srvBlock = lst->servers[i];
            const key *k = findKey(*srvBlock, "server_name");
            if (k && !k->values.empty())
            {
                if (k->values[0] == hostHeader)
                    return srvBlock;
            }
        }
    }

    // fallback : prendre le premier comme dans NGINX
    return lst->servers[0];
}
