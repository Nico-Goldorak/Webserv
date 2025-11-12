/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 14:02:26 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/12 17:12:09 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/select.h> // for io multiplexing (select)
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char const *argv[])
{
	(void)argc;
	(void)argv;

	try
	{
		
		int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

		sockaddr_in serverAddress;
		serverAddress.sin_family = AF_INET;
		serverAddress.sin_port = htons(8080);
		serverAddress.sin_addr.s_addr = INADDR_ANY;

		bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress));
		listen(serverSocket, 5);

		int clientSocket = accept(serverSocket, NULL, NULL);

		char buffer[1024] = {0};
		recv(clientSocket, buffer, sizeof(buffer), 0);
		std::cout << "Message from client: " << buffer << std::endl;
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}
	return 0;
}
