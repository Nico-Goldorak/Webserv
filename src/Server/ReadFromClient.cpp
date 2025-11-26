
#include "../../inc/Server/TCPserver.hpp"
#include "../../inc/temp.hpp" // header miteux ?


void TCPserver::parseRequestLineAndHeaders(Client &client, const std::string &headersPart)
{
    std::istringstream stream(headersPart);
    std::string line;

    std::getline(stream, line);  // "GET /index.html HTTP/1.1"
    if (!line.empty() && line[line.size() - 1] == '\r')
        line.erase(line.size() - 1);

    std::istringstream rl(line);
    rl >> client.request.method >> client.request.target >> client.request.version;

	//parse headers
    while (std::getline(stream, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        if (line.empty())
            break;

        size_t colon = line.find(':');
        if (colon != std::string::npos)
        {
            std::string key = line.substr(0, colon);
            std::string value = line.substr(colon + 1);
            if (!value.empty() && value[0] == ' ')
                value.erase(0, 1);

            client.request.headers[key] = value;

            if (key == "Content-Length")
            {
                client.bodyExpected = atoi(value.c_str()); //atoi pas autorisé, mettre ft_atoi
            }
        }
    }
}


void TCPserver::ReadfromClient(Client &client)
{
	char buffer[4096];
	ssize_t bytes = recv(client.fd, buffer, sizeof(buffer), 0);

	// erreurs
	if (bytes <= 0)
	{
		// recv = 0 → client a fermé proprement
		// recv < 0 → erreur (gérée ailleurs par poll)
		client.state = CLOSE_CONNECTION;
		client.wantRead = false;
		return;
	}
	client.recvBuffer.append(buffer, bytes);

	if (!client.request.headersComplete)
	{
		size_t pos = client.recvBuffer.find("\r\n\r\n");

		if (pos != std::string::npos)
		{
			// fin des headers atteint
			client.request.headersComplete = true;

			// ??
			std::string headersPart = client.recvBuffer.substr(0, pos + 2);

			parseRequestLineAndHeaders(client, headersPart);

			// retirer la partie headers du buffer
			client.recvBuffer.erase(0, pos + 4);

			if (client.bodyExpected == 0)
			{
				client.request.bodyComplete = true;
				client.state = HANDLE_REQUEST;
				client.wantRead = false;
				client.wantWrite = false;
				return;
			}
		}
		else
		{
			// pas encore 'trouvé' la fin des headers → attendre plus de bytes
			return;
		}
	}

	if (!client.request.bodyComplete)
	{
		client.request.body.append(client.recvBuffer);
		client.bodyReceived += client.recvBuffer.size();

		client.recvBuffer.clear();

		if (client.bodyReceived >= client.bodyExpected)
		{
			client.request.bodyComplete = true;

			// body complet -> faut traiter requete
			client.state = HANDLE_REQUEST;
			client.wantRead = false;
			return;
		}
	}
}
