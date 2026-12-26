/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kuyu <kuyu@student.codam.nl>               +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/08 23:03:15 by kuyu              #+#    #+#             */
/*   Updated: 2026/11/09 09:15:40 by kuyu             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "PmergeMe.hpp"
#include <iostream>
#include <exception>

int	main(int argc, char *argv[])
{
	try
	{
		PmergeMe sorter;
		sorter.run(argc, argv);
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error: " <<e.what() << std::endl;
		return (1);
	}
	return (0);
}