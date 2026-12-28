/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_utils.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 15:48:01 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 15:48:02 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	cleanup_after_dongles(int tnum, t_dongle *dongles, t_sim *data)
{
	int	i;

	i = 0;
	while (i < tnum)
	{
		pthread_mutex_destroy(&dongles[i].mutex);
		pthread_cond_destroy(&dongles[i].cond);
		i++;
	}
	pthread_mutex_destroy(&data->log_mutex);
	free(dongles);
}

void	cleanup(int tnum, t_dongle *dongles, t_sim *data, t_coder *coders)
{
	int	i;

	i = 0;
	while (i < tnum)
	{
		pthread_mutex_destroy(&coders[i].state_mutex);
		i++;
	}
	i = 0;
	while (i < data->num_coders)
	{
		pthread_mutex_destroy(&dongles[i].mutex);
		pthread_cond_destroy(&dongles[i].cond);
		i++;
	}
	pthread_mutex_destroy(&data->log_mutex);
	free(dongles);
	free(coders);
}

int	init_dongles(int tnum, t_dongle *dongles)
{
	int	i;

	i = 0;
	while (i < tnum)
	{
		if (pthread_mutex_init(&dongles[i].mutex, NULL) != 0)
			return (i);
		if (pthread_cond_init(&dongles[i].cond, NULL) != 0)
		{
			pthread_mutex_destroy(&dongles[i].mutex);
			return (i);
		}
		dongles[i].in_use = 0;
		dongles[i].available_at_ms = 0;
		dongles[i].queue.size = 0;
		dongles[i].queue.next_seq = 0;
		i++;
	}
	return (i);
}

int	simulation_preparation(int tnum, t_coder **coders,
	t_dongle **dongles, t_sim *data)
{
	int	i;

	*coders = malloc(tnum * sizeof(t_coder));
	if (*coders == NULL)
		return (1);
	*dongles = malloc(tnum * sizeof(t_dongle));
	if (*dongles == NULL)
	{
		free(*coders);
		return (1);
	}
	if (pthread_mutex_init(&data->log_mutex, NULL) != 0)
	{
		free(*dongles);
		free(*coders);
		return (1);
	}
	i = init_dongles(tnum, *dongles);
	if (i != tnum)
	{
		cleanup_after_dongles(i, *dongles, data);
		free(*coders);
		return (1);
	}
	return (0);
}

int	simulation_initialisation(int tnum, t_coder **coders,
	t_dongle **dongles, t_sim *data)
{
	int	i;

	if (simulation_preparation(tnum, coders, dongles, data) != 0)
		return (1);
	data->coders = *coders;
	data->dongles = *dongles;
	data->stop = 0;
	gettimeofday(&data->start_time, NULL);
	i = init_coders(*coders, tnum, *dongles, data);
	if (i != tnum)
	{
		cleanup(i, *dongles, data, *coders);
		return (1);
	}
	return (0);
}
