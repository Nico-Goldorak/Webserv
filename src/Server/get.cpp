
#include "../../inc/Server/TCPserver.hpp"


void TCPserver::handleGET(Client &client, const std::string &path)
{
    std::ifstream file(path.c_str());
    if (!file)
    {
        generateErrorResponse(client, 404);
        return;
    }

    std::string body;
    std::string line;
    while (std::getline(file, line))
    {
        body += line;
        body += "\n";
    }

    std::string header =
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: " + intToStr(body.size()) + "\r\n"
        "Content-Type: text/html\r\n"
        "Connection: close\r\n\r\n";

    client.sendBuffer = header + body;
    client.wantWrite = true;
    client.state = SEND_RESPONSE;
}
