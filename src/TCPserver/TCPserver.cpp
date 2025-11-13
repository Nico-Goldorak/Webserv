/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   TCPserver.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/13 13:48:26 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/13 16:07:00 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../inc/TCPserver/TCPserver.hpp"

int setup_serverSocket(const Config config)
{
	for (size_t i = 0; i < (config.getListeningPorts()).size(); i++)
	{
		int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
		if (serverSocket < 0)
		{
			std::cerr << "Server Socket " << i << " : creation failed\n";
			//close all fdsockets;
		}

		int opt = 1;
		if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)))
		{
			std::cerr << "Set socket option failed\n";
		}
		sockaddr_in serverAddress;
		serverAddress.sin_family = AF_INET;
		serverAddress.sin_port = htons(config.getListeningPorts()[i]);
		serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);
		
		if(bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0)
		{
			std::cerr << "Failed to bind server socket to ip and a port";
			//close all fdsockets;
		}	
		if (listen(serverSocket, SOMAXCONN) < 0)
		{
			std::cerr << "Failed to listen";
			//close all fdsockets;
		}
		if(fcntl(serverSocket, F_SETFL, O_NONBLOCK) < 0)
		{
			std::cerr << "Failed to make socket non blocking";
			//close all fdsocket
		}
		
	}
	
	
}