/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   queue.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 15:51:31 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 15:51:33 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	push(t_queue *q, int cid, long key, int scheduler)
{
	t_req	req;
	long	seq;

	if (q->size >= 2)
		return (-1);
	seq = q->next_seq++;
	req.cid = cid;
	if (scheduler == EDF)
		req.key = key;
	else
		req.key = seq;
	req.seq = seq;
	q->heap[q->size++] = req;
	sift_up(q);
	return (0);
}

int	pop(t_queue *q)
{
	if (q->size <= 0)
		return (-1);
	swap(&q->heap[0], &q->heap[--q->size]);
	sift_down(q);
	return (0);
}

int	remove_from_queue(t_queue *q, int cid)
{
	int	i;

	i = 0;
	while (i < q->size && q->heap[i].cid != cid)
		i++;
	if (i == q->size)
		return (-1);
	swap(&q->heap[i], &q->heap[--q->size]);
	return (0);
}
