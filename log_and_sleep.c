/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log_and_sleep.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 15:46:14 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 15:46:29 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	log_event(char *msg, int wid, t_sim *data)
{
	long		msec_delta;
	t_time		now;

	lock(&data->log_mutex);
	if (data->stop != 0)
	{
		unlock(&data->log_mutex);
		return ;
	}
	gettimeofday(&now, NULL);
	msec_delta = time_sub(now, data->start_time);
	printf("%ld %d %s\n", msec_delta, wid, msg);
	unlock(&data->log_mutex);
}

void	log_burnout(t_sim *ctx, int id)
{
	t_time	now;
	int		should_wake;
	long	timestamp;

	should_wake = 0;
	lock(&ctx->log_mutex);
	gettimeofday(&now, NULL);
	timestamp = time_sub(now, ctx->start_time);
	if (!ctx->stop)
	{
		ctx->stop = 1;
		should_wake = 1;
		printf("%ld %d %s\n", timestamp, id, "burned out");
	}
	unlock(&ctx->log_mutex);
	if (should_wake)
		wake_all_dongles(ctx);
}

int	was_awaken(int msec, t_sim *data)
{
	struct timeval	time;
	struct timeval	now;

	gettimeofday(&time, NULL);
	now = time;
	while (time_sub(now, time) < msec)
	{
		if (sim_term(data))
			return (1);
		usleep(250);
		gettimeofday(&now, NULL);
	}
	return (0);
}

void	wake_all_dongles(t_sim *ctx)
{
	int	tnum;
	int	i;

	tnum = ctx->num_coders;
	i = 0;
	while (i < tnum)
	{
		lock(&ctx->dongles[i].mutex);
		pthread_cond_broadcast(&ctx->dongles[i].cond);
		unlock(&ctx->dongles[i].mutex);
		i++;
	}
}
