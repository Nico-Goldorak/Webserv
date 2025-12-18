
#include "../../../inc/Server/TCPserver.hpp"

void TCPserver::handleDELETE(Client &client, const std::string &path)
{
    struct stat st;

    if (stat(path.c_str(), &st) < 0)
    {
        generateErrorResponse(client, 404);
        return;
    }

    // Refuser suppression de dossiers
    if (S_ISDIR(st.st_mode))
    {
        generateErrorResponse(client, 403);
        return;
    }

    if (remove(path.c_str()) != 0)
    {
        generateErrorResponse(client, 500);
        return;
    }

    std::string body = "<h1>Deleted</h1>";
    //finalizeResponse(client, body, 200, "OK");
}
