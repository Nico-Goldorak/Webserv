/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 17:44:17 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/12 19:34:15 by nicolive         ###   ########.fr       */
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


ConfigParser::ConfigParser(const std::string &filename)
    : filename_(filename) {}

bool ConfigParser::hasExtension(const std::string &filename, const std::string &ext) const {
    if (filename.length() >= ext.length()) {
        return (0 == filename.compare(filename.length() - ext.length(), ext.length(), ext));
    }
    return false;
}

void ConfigParser::parse() {
    if (!hasExtension(filename_, ".conf"))
        throw std::runtime_error("Error: Config file must have .conf extension.");

    std::ifstream file(filename_.c_str());
    if (!file.is_open())
        throw std::runtime_error("Error: Cannot open file " + filename_);

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();

    std::vector<std::string> tokens = tokenize(content);
    size_t pos = 0;

    while (pos < tokens.size()) {
        if (tokens[pos] == "server") {
            servers_.push_back(parseBlock(tokens, pos));
        } else {
            throw std::runtime_error("Unexpected token: " + tokens[pos]);
        }
    }
}

// ---------------- TOKENIZER ----------------
std::vector<std::string> ConfigParser::tokenize(const std::string &content) {
    std::vector<std::string> tokens;
    std::string token;

    for (size_t i = 0; i < content.size(); ++i) {
        char c = content[i];

        if (std::isspace(static_cast<unsigned char>(c)))
            continue;
        else if (c == '{' || c == '}' || c == ';') {
            tokens.push_back(std::string(1, c));
        } else {
            token.clear();
            while (i < content.size() && 
                   !std::isspace(static_cast<unsigned char>(content[i])) &&
                   content[i] != '{' && content[i] != '}' && content[i] != ';') {
                token += content[i];
                ++i;
            }
            --i;
            tokens.push_back(token);
        }
    }

    return tokens;
}

// ---------------- BLOCK PARSING ----------------
Block ConfigParser::parseBlock(std::vector<std::string> &tokens, size_t &pos) {
    Block block;
    block.name = tokens[pos++]; // e.g. "server" or "location"

    // Collect block args until '{'
    while (pos < tokens.size() && tokens[pos] != "{") {
        block.args.push_back(tokens[pos++]);
    }

    if (pos == tokens.size() || tokens[pos] != "{")
        throw std::runtime_error("Expected '{' after block name " + block.name);

    ++pos; // skip '{'

    // Parse inside block
    while (pos < tokens.size() && tokens[pos] != "}") {
        if (tokens[pos] == "location" || tokens[pos] == "server") {
            block.children.push_back(parseBlock(tokens, pos));
        } else {
            block.directives.push_back(parseDirective(tokens, pos));
        }
    }

    if (pos == tokens.size() || tokens[pos] != "}")
        throw std::runtime_error("Expected '}' to close block " + block.name);

    ++pos; // skip '}'
    return block;
}

// ---------------- DIRECTIVE PARSING ----------------
Directive ConfigParser::parseDirective(std::vector<std::string> &tokens, size_t &pos) {
    Directive dir;
    dir.name = tokens[pos++];

    while (pos < tokens.size() && tokens[pos] != ";") {
        dir.values.push_back(tokens[pos++]);
    }

    if (pos == tokens.size() || tokens[pos] != ";")
        throw std::runtime_error("Expected ';' after directive: " + dir.name);

    ++pos; // skip ';'
    return dir;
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
