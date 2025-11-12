/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 14:06:22 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/12 14:13:07 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char const *argv[])
{
	(void)argc;
	(void)argv;

	try
	{
		int clientSocket = socket(AF_INET, SOCK_STREAM, 0);

		// specifying address
		sockaddr_in serverAddress;
		serverAddress.sin_family = AF_INET;
		serverAddress.sin_port = htons(8080);
		serverAddress.sin_addr.s_addr = INADDR_ANY;

		// sending connection request
		connect(clientSocket, (struct sockaddr*)&serverAddress,
				sizeof(serverAddress));

		// sending data
		const char* message = "Hello, server!";
		send(clientSocket, message, strlen(message), 0);

		// closing socket
		close(clientSocket);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}
	
	return 0;
}
