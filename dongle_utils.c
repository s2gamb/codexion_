/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_utils.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 15:59:00 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 15:59:03 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000L + tv.tv_usec / 1000L);
}

static long	coder_deadline_us(t_coder *coder, t_sim *ctx)
{
	struct timeval	lct;

	lock(&coder->state_mutex);
	lct = coder->last_compile_time;
	unlock(&coder->state_mutex);
	return (lct.tv_sec * 1000000L + lct.tv_usec
		+ (long)ctx->time_to_burnout * 1000L);
}

static int	wait_and_claim(t_dongle *dongle, t_sim *ctx, int cid)
{
	struct timespec	abstime;

	while (!sim_term(ctx) && (dongle->in_use
			|| !is_first(&dongle->queue, cid)
			|| now_ms() < dongle->available_at_ms))
	{
		if (dongle->in_use || !is_first(&dongle->queue, cid))
			pthread_cond_wait(&dongle->cond, &dongle->mutex);
		else
		{
			abstime.tv_sec = dongle->available_at_ms / 1000L;
			abstime.tv_nsec = (dongle->available_at_ms % 1000L) * 1000000L;
			pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &abstime);
		}
	}
	if (sim_term(ctx))
	{
		remove_from_queue(&dongle->queue, cid);
		unlock(&dongle->mutex);
		return (0);
	}
	pop(&dongle->queue);
	dongle->in_use = 1;
	unlock(&dongle->mutex);
	return (1);
}

int	acquire_dongle(t_dongle *dongle, t_sim *ctx, t_coder *coder)
{
	long	deadline;

	deadline = 0;
	if (ctx->scheduler == EDF)
		deadline = coder_deadline_us(coder, ctx);
	lock(&dongle->mutex);
	if (sim_term(ctx))
	{
		unlock(&dongle->mutex);
		return (0);
	}
	if (push(&dongle->queue, coder->cid, deadline, ctx->scheduler) != 0)
	{
		unlock(&dongle->mutex);
		fprintf(stderr, "Push at full size\n");
		set_stop(ctx);
		return (0);
	}
	if (!wait_and_claim(dongle, ctx, coder->cid))
		return (0);
	log_event("has taken a dongle", coder->cid, ctx);
	return (1);
}

void	release_dongle(t_dongle *dongle, t_sim *ctx)
{
	lock(&dongle->mutex);
	dongle->in_use = 0;
	dongle->available_at_ms = now_ms() + ctx->dongle_cooldown;
	pthread_cond_broadcast(&dongle->cond);
	unlock(&dongle->mutex);
}
