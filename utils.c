/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 15:45:06 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 15:45:10 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	lock(pthread_mutex_t *mutex)
{
	pthread_mutex_lock(mutex);
}

void	unlock(pthread_mutex_t *mutex)
{
	pthread_mutex_unlock(mutex);
}

long	time_sub(struct timeval now, struct timeval was)
{
	long	sec_delta;
	long	usec_delta;

	sec_delta = now.tv_sec - was.tv_sec;
	usec_delta = now.tv_usec - was.tv_usec;
	return ((sec_delta * 1000000L + usec_delta) / 1000L);
}

int	sim_term(t_sim *data)
{
	int	stop;

	lock(&data->log_mutex);
	stop = data->stop;
	unlock(&data->log_mutex);
	return (stop);
}

void	set_stop(t_sim *data)
{
	lock(&data->log_mutex);
	data->stop = 1;
	unlock(&data->log_mutex);
	wake_all_dongles(data);
}
