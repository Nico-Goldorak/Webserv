/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 16:56:24 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/24 14:40:56 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "temp.hpp"

int main(int argc, char const *argv[])
{
	std::string config_path;
	if (argc == 1)
		config_path = DEFAULT_CONFIG_PATH;
	else if (argc == 2)
		config_path = argv[1];
	else 
	{
		std::cerr << "Error : too many arguments" << std::endl;
		return 1;
	}
	
	try
	{
		Config config(config_path);
		config.debugPrintConfig();
		// setup_serverSocket(config);
		// int serverSocket = socket(AF_INET, SOCK_STREAM, 0);

		// sockaddr_in serverAddress;
		// serverAddress.sin_family = AF_INET;
		// serverAddress.sin_port = htons(config.getListeningPorts()[0]);
		// serverAddress.sin_addr.s_addr = INADDR_ANY; //(127.0.0.1)
		
		// bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress));
		// listen(serverSocket, 5);
		// int clientSocket = accept(serverSocket, NULL, NULL);

		// char buffer[1024] = {0};
		// recv(clientSocket, buffer, sizeof(buffer), 0);
		// std::cout << "Message from client: " << buffer << std::endl;
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}
	return 0;
}
