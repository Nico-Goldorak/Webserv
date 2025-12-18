/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   getterConfig.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.42belgium.be    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/13 13:04:06 by nicolive          #+#    #+#             */
/*   Updated: 2025/12/18 11:43:24 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../inc/config/Config.hpp"


std::vector<Block> Config::getServer() const
{
	return this->_servers;
}
