
#include "../../inc/Server/TCPserver.hpp"

void TCPserver::WritetoClient(Client &client)
{
	ssize_t bytes = send(client.fd, client.sendBuffer.c_str(), client.sendBuffer.size(), 0);

	if (bytes <= 0)
	{
		client.state = CLOSE_CONNECTION;
		return;
	}

	client.sendBuffer.erase(0, bytes);

	if (client.sendBuffer.empty())
	{
		client.wantWrite = false;
		client.state = CLOSE_CONNECTION;
	}
}
