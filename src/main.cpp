/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/12 16:56:24 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/13 16:07:23 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/temp.hpp"

int main(int argc, char const *argv[]) {
  std::string config_path;

  if (argc == 1)
    config_path = DEFAULT_CONFIG_PATH;
  else if (argc == 2)
    config_path = argv[1];
  else {
    std::cerr << "Error: too many arguments" << std::endl;
    return 1;
  }

  try {
    Config config(config_path);
    TCPserver server(config); // parses config, builds listeners, creates sockets

    // Later: pass server.getListenFds() to your teammate’s event loop
    // For now, maybe just print which ports/hosts you’re listening on.
  } catch (const std::exception &e) {
    std::cerr << "Fatal error: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}
