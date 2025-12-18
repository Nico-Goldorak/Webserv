
#include "../../inc/Server/TCPserver.hpp"

std::string getStatusText(int status)
{
    switch (status) {
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        case 500: return "Internal Server Error";
        default:  return "Error";
    }
}


void TCPserver::generateErrorResponse(Client &client, int status)
{
    std::string errorFile;
	(void)status;
    // chercher error_page dans location
    if (client.locationBlock)
		;
        //errorFile = getErrorPage(*client.locationBlock, status);

    // chercher dans server
    if (errorFile.empty() && client.serverBlock)
		;
        //errorFile = getErrorPage(*client.serverBlock, status);

    // si fichier existe → servir fichier
    // if (!errorFile.empty() && fileExists(errorFile))
    // {
    //     serveFile(client, errorFile, status);
    //     return;
    // }

    // fallback HTML minimal
    //generateBasicErrorResponse(client, status, getStatusText(status));
}
