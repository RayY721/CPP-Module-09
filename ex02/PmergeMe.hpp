/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   PmergeMe.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kuyu <kuyu@student.codam.nl>               +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/01 22:15:05 by kuyu              #+#    #+#             */
/*   Updated: 2026/12/26 20:43:17 by kuyu             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PMERGEME_HPP
# define PMERGEME_HPP

#include <vector>
#include <deque>
class PmergeMe
{
	private:
		typedef	std::vector<int>::size_type Index;

		std::vector<int>	_vector;
		std::deque<int>		_deque;

		void	loadVector(int argc, char *argv[]);
		void	loadDeque(int argc, char *argv[]);
		void	sortVector();
		void	sortDeque();
		void	sortVectorBlocks(Index size);
		void	insertVectorPending(std::vector<Index>& main, Index bTail, Index aTail);

		void	sortDequeBlocks(Index size);
		void	insertDequePending(std::deque<Index>& main, Index bTail, Index aTail);

		static int	parsePositiveInt(const char *arg);

	public:
		PmergeMe();
		PmergeMe(const PmergeMe &other);
		PmergeMe &operator=(const PmergeMe &other);
		~PmergeMe();

		void	run(int argc, char *argv[]);
};

#endif