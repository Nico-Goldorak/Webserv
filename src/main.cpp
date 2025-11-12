/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 16:56:24 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/12 18:29:03 by nicolive         ###   ########.fr       */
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
	
	Config config(config_path);
	return 0;
}
