/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   PmergeMe.cpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kuyu <kuyu@student.codam.nl>               +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/08 23:03:22 by kuyu              #+#    #+#             */
/*   Updated: 2026/12/26 20:16:56 by kuyu             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "PmergeMe.hpp"
#include <algorithm>
#include <stdexcept>
#include <climits>
#include <iomanip>
#include <iostream>
#include <time.h>
#include <utility>

PmergeMe::PmergeMe() {}

PmergeMe::PmergeMe(const PmergeMe &other) : _vector(other._vector), _deque(other._deque) {}

PmergeMe &PmergeMe::operator=(const PmergeMe &other)
{
	if (this != &other)
	{
		_vector = other._vector;
		_deque = other._deque;
	}
	return (*this);
}

PmergeMe::~PmergeMe() {}

int	PmergeMe::parsePositiveInt(const char *arg)
{
	if (arg == NULL || *arg == '\0')
		throw std::invalid_argument("empty argument");
	int	value = 0;
	for (int i = 0; arg[i] != '\0'; i++)
	{
		if (arg[i] < '0' || arg[i] > '9')
			throw std::invalid_argument("expected a positive integer");
		int digit = arg[i] - '0';
		if (value > (INT_MAX - digit) / 10)
			throw std::out_of_range("integer is too large");
		value = value * 10 + digit;
	}
	if (value == 0)
		throw std::invalid_argument("integer must be positive");
	return (value);
}

static timespec	monotonicNow()
{
	timespec now;
	if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
		throw std::runtime_error("could not read monotonic clock");
	return now;
}

static double	elapsedMicroseconds(const timespec& start, const timespec& end)
{
	return (end.tv_sec - start.tv_sec) * 1000000.0
		+ (end.tv_nsec - start.tv_nsec) / 1000.0;
}

void	PmergeMe::run(int argc, char *argv[])
{
	if (argc < 2)
		throw std::invalid_argument("no input");

	const timespec vectorStart = monotonicNow();
	loadVector(argc, argv);
	sortVector();
	const timespec vectorEnd = monotonicNow();

	const timespec dequeStart = monotonicNow();
	loadDeque(argc, argv);
	sortDeque();
	const timespec dequeEnd = monotonicNow();

	std::cout << "Before:";
	for (int i = 1; i < argc; ++i)
		std::cout << ' ' << argv[i];
	std::cout << std::endl;
	std::cout << "After:";
	for (Index i = 0; i < _vector.size(); ++i)
		std::cout << ' ' << _vector[i];
	std::cout << std::endl;
	std::cout << std::fixed << std::setprecision(3);
	std::cout << "Time to process a range of " << _vector.size()
		<< " elements with std::vector : " << elapsedMicroseconds(vectorStart, vectorEnd) << " us\n";
	std::cout << "Time to process a range of " << _deque.size()
		<< " elements with std::deque : " << elapsedMicroseconds(dequeStart, dequeEnd) << " us\n";
}

void	PmergeMe::loadVector(int argc, char *argv[])
{
	_vector.clear();
	_vector.reserve(argc - 1);

	for (int i = 1; i < argc; i++)
		_vector.push_back(parsePositiveInt(argv[i]));
}

void	PmergeMe::loadDeque(int argc, char *argv[])
{
	_deque.clear();
	for (int i = 1; i < argc; ++i)
		_deque.push_back(parsePositiveInt(argv[i]));
}

void	PmergeMe::sortVector()
{
	sortVectorBlocks(1);
}

void	PmergeMe::sortVectorBlocks(Index size)
{
	const Index blocks = _vector.size() / size;
	if (blocks < 2)
		return ;
	
	for (Index pair = 0; pair < blocks / 2; ++pair)
	{
		const Index left = 2 * pair * size;
		const Index right = left + size;

		if (_vector[left + size - 1] > _vector[right + size - 1])
		{
			for (Index offset = 0; offset < size; ++offset)
				std::swap(_vector[left + offset], _vector[right + offset]);
		}
	}
	sortVectorBlocks(size * 2);

	std::vector<Index>	main;
	main.push_back(size - 1);

	for (Index pair = 0; pair < blocks / 2; ++pair)
	{
		const Index aTail = 2 * size * (pair + 1) - 1;
		main.push_back(aTail);
	}

	const Index lastB = blocks / 2 + blocks % 2;		// number of B blocks
	
	Index prev = 1;
	Index curr = 3;
	while (prev < lastB)
	{
		const Index start = std::min(curr, lastB);

		for (Index k = start; k > prev; --k)
		{
			// b[k]; 2 * k - 1 block; tail_subscript = (2 * k - 1) * size - 1
			const Index bTail = (2 * k - 1) * size - 1;
			// a[k]; 2 * k block; tail_subscript = 2 * k * size - 1
			const Index aTail = (k <= blocks /2) ? 2 * k * size - 1 : _vector.size();

			insertVectorPending(main, bTail, aTail);
		}

		const Index next = curr + 2 * prev;
		prev = curr;
		curr = next;
	}
	std::vector<int>	ordered;
	ordered.reserve(blocks * size);

	// Example: each block contains 2 values.
	// Index:     0  1    2  3
	// _vector:  [3  8]  [1  5]
	//
	// main = [3, 1] stores block-tail indices in the desired order.
	// Tail 3: copy indices 2 (first) and 3 (tail) -> [1, 5].
	// Tail 1: copy indices 0 (first) and 1 (tail) -> [3, 8].
	// ordered = [1, 5, 3, 8]. Write it back after copying both blocks.
	for (Index i = 0; i < main.size(); ++i)
	{
		const Index tail = main[i];
		const Index first = tail - (size - 1);
		// insert at the end of ordered, the elements from _vector[first] to _vector[tail], inclusive: [,)
		ordered.insert(ordered.end(), _vector.begin() + first, _vector.begin() + tail + 1);
	}
	std::copy(ordered.begin(), ordered.end(), _vector.begin());
}

// aTail is the index of the partner's last element in _vector.
// main stores block-tail indices, so we look up aTail in main.
// Its position in main becomes hi, the exclusive upper bound for binary search.
//
// Example: insert 3. Its partner is 8.
//
// _vector index:        0  1  2  3
// _vector value:        1  5  3  8
//                                ^ aTail = 3
//
// main position:        0  1  2
// stored _vector index: 0  1  3
// corresponding value:  1  5  8
//                             ^ hi = 2
//
// main[2] holds aTail, so hi = 2. Binary search uses [0, 2):
// it searches the values 1 and 5, excluding the partner 8.
void	PmergeMe::insertVectorPending(std::vector<Index>& main, Index bTail, Index aTail)
{
	Index lo = 0;
	Index hi = main.size();

	if (aTail != _vector.size())
	{
		hi = std::find(main.begin(), main.end(), aTail) - main.begin();
	}

	while (lo < hi)
	{
		const Index mid = lo + (hi - lo) / 2;

		if (_vector[bTail] < _vector[main[mid]])
			hi = mid;
		else
			lo = mid + 1;
	}
	main.insert(main.begin() + lo, bTail);
}

void	PmergeMe::sortDeque()
{
	sortDequeBlocks(1);
}

void	PmergeMe::sortDequeBlocks(Index size)
{
	const Index blocks = _deque.size() / size;
	if (blocks < 2)
		return ;

	for (Index pair = 0; pair < blocks / 2; ++pair)
	{
		const Index left = 2 * pair * size;
		const Index right = left + size;

		if (_deque[left + size - 1] > _deque[right + size - 1])
		{
			for (Index offset = 0; offset < size; ++offset)
				std::swap(_deque[left + offset], _deque[right + offset]);
		}
	}
	sortDequeBlocks(size * 2);

	std::deque<Index>	main;
	main.push_back(size - 1);

	for (Index pair = 0; pair < blocks / 2; ++pair)
	{
		const Index aTail = 2 * size * (pair + 1) - 1;
		main.push_back(aTail);
	}

	const Index lastB = blocks / 2 + blocks % 2;

	Index prev = 1;
	Index curr = 3;
	while (prev < lastB)
	{
		const Index start = std::min(curr, lastB);

		for (Index k = start; k > prev; --k)
		{
			const Index bTail = (2 * k - 1) * size - 1;
			const Index aTail = (k <= blocks / 2) ? 2 * k * size - 1 : _deque.size();

			insertDequePending(main, bTail, aTail);
		}

		const Index next = curr + 2 * prev;
		prev = curr;
		curr = next;
	}
	std::deque<int>	ordered;

	for (Index i = 0; i < main.size(); ++i)
	{
		const Index tail = main[i];
		const Index first = tail - (size - 1);
		ordered.insert(ordered.end(), _deque.begin() + first, _deque.begin() + tail + 1);
	}
	std::copy(ordered.begin(), ordered.end(), _deque.begin());
}

void	PmergeMe::insertDequePending(std::deque<Index>& main, Index bTail, Index aTail)
{
	Index lo = 0;
	Index hi = main.size();

	if (aTail != _deque.size())
	{
		hi = std::find(main.begin(), main.end(), aTail) - main.begin();
	}

	while (lo < hi)
	{
		const Index mid = lo + (hi - lo) / 2;

		if (_deque[bTail] < _deque[main[mid]])
			hi = mid;
		else
			lo = mid + 1;
	}
	main.insert(main.begin() + lo, bTail);
}
