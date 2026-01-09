/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils_transform.cpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nicolive <nicolive@student.s19.be>         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/13 11:14:16 by nicolive          #+#    #+#             */
/*   Updated: 2025/11/13 13:44:34 by nicolive         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../inc/utils/utils.hpp"

int strToInt(const std::string &str) {
    std::stringstream ss(str);
    int value;
    ss >> value;
    if (ss.fail())
        throw std::runtime_error("Invalid port value : " + str);
    return value;
}

std::string intToStr(const int &value) {
    std::stringstream ss;
    ss << value;
    std::string str = ss.str();
    return str;
}

std::string joinPath(std::string a, std::string b) {
    if (a.empty())
        return b;
    if (b.empty())
        return a;

    bool aSlash = (a[a.size() - 1] == '/');
    bool bSlash = (b[0] == '/');

    if (aSlash && bSlash)
        a.erase(a.size() - 1);
    else if (!aSlash && !bSlash)
        a += "/";

    return a + b;
}

int ft_atoi(const char *str) {
    int sign;
    long res;
    long buff;

    sign = 1;
    res = 0;
    buff = 0;
    while (*str == 32 || (*str >= 9 && *str <= 13))
        str++;
    if (*str == '-')
        sign *= (-1);
    if (*str == '-' || *str == '+')
        str++;
    while (*str >= '0' && *str <= '9') {
        res = res * 10 + *str++ - '0';
        if (buff > res && sign > 0)
            return (-1);
        else if (buff > res && sign < 0)
            return (0);
        buff = res;
    }
    return ((int)sign * res);
}
