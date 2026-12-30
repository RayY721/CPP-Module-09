/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   BitcoinExchange.cpp                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kuyu <kuyu@student.codam.nl>               +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 22:35:48 by kuyu              #+#    #+#             */
/*   Updated: 2026/11/08 22:40:38 by kuyu             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "BitcoinExchange.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cctype>
#include <cstdlib>
#include <stdexcept>

BitcoinExchange::BitcoinExchange() {}

BitcoinExchange::BitcoinExchange(const BitcoinExchange &other) : _rates(other._rates) {}

BitcoinExchange &BitcoinExchange::operator=(const BitcoinExchange &other)
{
	if (this != &other)
		this->_rates = other._rates;
	return (*this);
}

BitcoinExchange::~BitcoinExchange() {}

void	BitcoinExchange::loadDatabase(const std::string &filename)
{
	std::ifstream	file(filename);		// or filename.c_str()
	if (!file)
		throw std::runtime_error("could not open csv file");

	std::string	line;
	std::getline(file, line);	// assuming the first line is a header and skip it

	while (std::getline(file, line))
	{
		std::istringstream	row(line);
		std::string	date;
		float	rate;

		if (std::getline(row, date, ',') && row >> rate)
			_rates[date] = rate;
	}
}

void	BitcoinExchange::processInputFile(const std::string &filename)
{
	std::ifstream	file(filename);
	if (!file)
		throw std::runtime_error("could not open input file");

	std::string	line;
	bool		firstLine = true;
	while (std::getline(file, line))
	{
		if (firstLine)
		{
			firstLine = false;
			if (line == "date | value" || line == "date | value\r")
				continue;
		}
		processLine(line);
	}
	if (file.bad() || !file.eof())
		throw std::runtime_error("could not read input file");
	if (firstLine)
		throw std::runtime_error("input file contains no lines");
}

static bool	exceedsLimit(double amount, const std::string &digits)
{
	if (amount != 1000)
		return amount > 1000;
	// At the rounding boundary, 999.99... starts with 9, while
	// 1000.00... starts with 1 and exceeds 1000 only if another digit is nonzero.
	const std::string::size_type first = digits.find_first_of("123456789");
	return digits[first] == '1'
		&& digits.find_first_of("123456789", first + 1) != std::string::npos;
}

void	BitcoinExchange::processLine(const std::string &line)
{
	std::istringstream	row(line);
	std::string	date;
	std::string	token;
	char		extra;
	if (!std::getline(row, date, '|') || !(row >> token) || row >> extra
		|| token.find_first_not_of("0123456789+-.eE") != std::string::npos)
	{
		std::cout << "Error: bad input => " << line << std::endl;
		return;
	}
	char *end;
	const double amount = std::strtod(token.c_str(), &end);
	while (!date.empty() && (date.back() == ' ' || date.back() == '\t'))
		date.pop_back();
	if (*end != '\0' || !isValidDate(date))
	{
		std::cout << "Error: bad input => " << line << std::endl;
		return;
	}
	const std::string significand = token.substr(0, token.find_first_of("eE"));
	if (token[0] == '-' && significand.find_first_of("123456789") != std::string::npos)
	{
		std::cout << "Error: not a positive number." << std::endl;
		return;
	}
	if (exceedsLimit(amount, significand))
	{
		std::cout << "Error: too large a number." << std::endl;
		return;
	}
	std::map<std::string, float>::const_iterator it = _rates.upper_bound(date);
	if (it == _rates.begin())
	{
		std::cout << "Error: No earlier exchange rate for " << date << std::endl;
		return;
	}
	--it;
	std::cout << date << " => " << amount << " = " << amount * it->second << std::endl;
}

bool	BitcoinExchange::isValidDateFormat(const std::string &date) const
{
	if (date.size() != 10 || date[4] != '-' || date[7] != '-')
		return (false);

	for (std::size_t i = 0; i < date.size(); i++)
	{
		if (i == 4 || i == 7)
			continue;
		if (!std::isdigit(static_cast<unsigned char>(date[i])))
			return (false);

	}
	return (true);
}

bool	BitcoinExchange::isValidDate(const std::string &date) const
{
	if(!isValidDateFormat(date))
		return (false);

	int	year = std::stoi(date.substr(0, 4));
	int	month = std::stoi(date.substr(5, 2));
	int	day = std::stoi(date.substr(8, 2));

	if (year < 1 || month < 1 || month > 12)
		return (false);
	int	daysInMonth[] = {31, 28, 31, 30, 31, 30,
						31, 31, 30, 31, 30, 31};
	bool	leapYear = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
	if (leapYear)
		daysInMonth[1] = 29;
	return day >= 1 && day <= daysInMonth[month - 1];
}
