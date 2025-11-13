/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 17:44:08 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/13 14:29:10 by nicolive         ###   ########.fr       */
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

#include "../../inc/utils/utils.hpp"

#define DEFAULT_CONFIG_PATH "./config/config.conf"

struct keys
{
	std::string name;
	std::vector<std::string> values;
};

struct Block
{
	std::string name;
	std::vector<std::string> paths;
	std::vector<keys> keys;
	std::vector<Block> childs;
};

class Config
{
	public:
		Config(const std::string filename);
		~Config();
	
		std::vector<int> getListeningPorts() const;
		std::vector<std::string> getHost() const;
		std::vector<Block> getServer() const;
		
	private:
			std::vector<Block> _servers;
			std::vector<int> _listeningPorts;
			std::vector<std::string> _hosts;
			
			void parseConfig(const std::string filename);
			
			bool isConfigFileValid(const std::string filename);
			void checkDuplicatePort(const std::vector<int> &_listeningPorts);
			
			std::vector<std::string> tokenization(const std::string &content);
			Block parseBlock(std::vector<std::string> &tokens, size_t &pos);
			keys parseKeys(std::vector<std::string> &tokens, size_t &pos);
};


#endif
