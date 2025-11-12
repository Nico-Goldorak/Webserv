/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 17:44:17 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/12 19:18:13 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../inc/config/Config.hpp"


Config::Config(const std::string filename) 
{
	if(!isConfigFileValid(filename))
		throw std::runtime_error("Type file for config not valid, expecting .conf file");
	parsConfig(filename);
}
	
Config::~Config()
{
	
}

void parsConfig(const std::string filename)
{
	std::ifstream file(filename.c_str());
	if(!file.is_open())
		throw std::runtime_error("Cannot open config file : " + filename);
		
	std::stringstream buffer;
	buffer << file.rdbuf();
	std::string content = buffer.str();
	file.close();

	std::vector<std::string> tokens = tokenize(content)
}
		

bool Config::isConfigFileValid(const std::string filename)
{
	std::string extension = ".conf";
	if (filename.length() >= extension.length())
	{
		if (filename.compare(filename.length() - extension.length(), extension.length(), extension) == 0 )
			return true;
	}
	return false;
}
