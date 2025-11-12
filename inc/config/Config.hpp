/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 17:44:08 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/12 19:15:33 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef __CONFIG_HPP__
#define __CONFIG_HPP__

#include <string>
#include <vector>
#include <stdexcept>
#include <fstream>
#include <iostream>
#include <sstream>



#define DEFAULT_CONFIG_PATH "config/config.conf"

struct keys
{
	std::string name;
	std::vector<std::string> values;
};

struct Block
{
	std::string name;
	std::string paths;
	std::vector<keys> keys;
	std::vector<Block> childs;
};

class Config
{
	private:
		std::vector<Block> _server;
		void parsConfig(const std::string filename);
		bool isConfigFileValid(const std::string filename);
	public:
		Config(const std::string filename);
		~Config();

		
};


#endif 