
#include "../../../inc/Server/TCPserver.hpp"


void TCPserver::handlePOST(Client &client, const std::string &path)
{
    // POST sans body = erreur
    if (client.request.body.empty())
    {
        generateErrorResponse(client, 400);
        return;
    }

    // Vérifier que le dossier parent existe
    size_t slash = path.find_last_of('/');
    if (slash == std::string::npos)
    {
        generateErrorResponse(client, 400);
        return;
    }

    std::string dir = path.substr(0, slash);
    struct stat st;

    if (stat(dir.c_str(), &st) < 0 || !S_ISDIR(st.st_mode))
    {
        generateErrorResponse(client, 404);
        return;
    }

    // Ouvrir/créer le fichier cible
    std::ofstream file(path.c_str(), std::ios::out | std::ios::binary);
    if (!file)
    {
        generateErrorResponse(client, 403);
        return;
    }

    file.write(client.request.body.c_str(), client.request.body.size());
    file.close();

    // Reponse succes
    std::string body = "<h1>Upload OK</h1>";

    //finalizeResponse(client, body, 201, "Created");
}
