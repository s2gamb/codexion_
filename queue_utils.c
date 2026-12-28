/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   queue_utils.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 16:07:38 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 16:07:40 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	req_less(t_req a, t_req b)
{
	if (a.key != b.key)
		return (a.key < b.key);
	return (a.seq < b.seq);
}

void	swap(t_req *a, t_req *b)
{
	t_req	t;

	t = *a;
	*a = *b;
	*b = t;
}

void	sift_up(t_queue *q)
{
	if (q->size == 2 && req_less(q->heap[1], q->heap[0]))
		swap(&q->heap[0], &q->heap[1]);
}

int	is_first(t_queue *q, int cid)
{
	return (q->size > 0 && q->heap[0].cid == cid);
}

void	sift_down(t_queue *q)
{
	sift_up(q);
}
