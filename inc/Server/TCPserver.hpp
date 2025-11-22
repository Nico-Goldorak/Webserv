/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   TCPserver.hpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/13 13:56:07 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/13 16:06:52 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef __TCPSERVER_HPP__
#define __TCPSERVER_HPP__

#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>

#include "../config/Config.hpp"

struct Listener {
  int fd;
  std::string host;
  int port;
  std::vector<const Block *> servers; // pointers to respective server blocks who are using this listener
};

class TCPserver {
public:
  TCPserver(const Config &cfg);
  ~TCPserver();

  const std::vector<int> &getListenFds() const;
  const std::vector<Listener> &getListeners() const;

private:
  const Config &_config;
  std::vector<Listener> _listeners;
  std::vector<int> _listenFds;

  void initListeners(); // build _listeners from Config::_servers. Assumes srvBlock._hosts and srvBlock._listeningPorts are within Block.
  void createListeningSockets();
  void closeAllSockets();
};

// Helpers to navigate key/value pairs
const keys *findKey(const Block &block, const std::string &name);                   // TODO:
std::vector<const keys *> findAllKeys(const Block &block, const std::string &name); // TODO:
std::string getStringValues(const Block &block, const std::string &name);
std::vector<int> getIntValues(const Block &block, const std::string &name);

#endif
