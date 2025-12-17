
#include "../../inc/Server/TCPserver.hpp"
#include <sstream>

std::string intToStr(int n)
{
    std::ostringstream oss;
    oss << n;
    return oss.str();
}


void TCPserver::handleRequest(Client &client)
{
    // ----------------------------------------------------
    // 1) CHOISIR LE SERVERBLOCK
    // ----------------------------------------------------
    if (!client.serverBlock)
        client.serverBlock = chooseServerBlock(client);

    if (!client.serverBlock)
    {
        generateErrorResponse(client, 500);
        return;
    }

    // ----------------------------------------------------
    // 2) CHOISIR LA LOCATION
    // ----------------------------------------------------
    client.locationBlock = findLocationBlock(*client.serverBlock, client.request.target);
    if (!client.locationBlock)
        client.locationBlock = client.serverBlock;

    // ----------------------------------------------------
    // 3) METHODES AUTORISEES ?
    // ----------------------------------------------------
    if (!isMethodAllowed(client))
    {
        generateErrorResponse(client, 405);
        return;
    }

    // ----------------------------------------------------
    // 4) RECUPERER ROOT
    // ----------------------------------------------------
    std::string root = getRoot(client);
    if (root.empty())
    {
        generateErrorResponse(client, 500, "No root defined");
        return;
    }

    // ----------------------------------------------------
    // 5) CONSTRUIRE CHEMIN FICHIER
    // ----------------------------------------------------
    std::string fullPath = buildFullPath(client, root);

    // ----------------------------------------------------
    // 6) STAT() -> vérifier existence
    // ----------------------------------------------------
    struct stat st;
    if (stat(fullPath.c_str(), &st) < 0)
    {
        generateErrorResponse(client, 404);
        return;
    }

    // ----------------------------------------------------
    // 7) SI REPERTOIRE -> chercher index
    // ----------------------------------------------------
    if (S_ISDIR(st.st_mode))
    {
        // TODO: gérer autoindex ici plus tard
        // TODO: chercher directive "index"
        generateErrorResponse(client, 403);
        return;
    }

    // ----------------------------------------------------
    // 8) ROUTAGE PAR METHODES
    // ----------------------------------------------------
    const std::string &method = client.request.method;

	if (method == "GET")
	{
		handleGET(client, fullPath);
		return;
	}
	else if (method == "POST")
	{
		handlePOST(client, fullPath);
		return;
	}
	else if (method == "DELETE")
	{
		handleDELETE(client, fullPath);
		return;
	}

    // ----------------------------------------------------
    // 9) DEFAULT
    // ----------------------------------------------------
    generateErrorResponse(client, 501);
}

