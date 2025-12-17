
#include "../../inc/Server/TCPserver.hpp"

std::string TCPserver::getRoot(const Client &client) const
{
	const key *k;

	// priorité à la location spécifique
	k = findKey(*client.locationBlock, "root");
	if (k && !k->values.empty())
		return k->values[0];

	// fallback -> serverBlock
	k = findKey(*client.serverBlock, "root");
	if (k && !k->values.empty())
		return k->values[0];

	return ""; // pas de root trouvé (erreur)
}

std::string TCPserver::buildFullPath(const Client &client, const std::string &root) const
{
    std::string path = client.request.target;

	if (path.size() > 1 && path[0] == '/')
		path = path.substr(1); // enlever le premier "/" pour concatération propre

	std::string full = root;
	if (full.size() > 0 && full[full.size() - 1] != '/')
		full += "/";

	full += path;
	return full;
}