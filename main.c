/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 15:49:15 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 15:49:17 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	run_simulation(t_sim *data, t_coder *coders, int tnum)
{
	int			started;
	int			ret;
	pthread_t	monitor;

	ret = 0;
	started = run_coder_threads(coders, tnum);
	if (started != tnum || pthread_create(&monitor, NULL,
			&monitoring_routine, data) != 0)
	{
		set_stop(data);
		ret = 1;
	}
	else if (pthread_join(monitor, NULL) != 0)
	{
		set_stop(data);
		ret = 1;
	}
	if (join_coders_threads(coders, started) != 0)
		ret = 1;
	return (ret);
}

int	main(int argc, char **argv)
{
	int			ret;
	t_coder		*coders;
	t_dongle	*dongles;
	t_sim		data;

	if (parse_args(argc, argv, &data) != 0)
	{
		fprintf(stderr, "Bad input\n");
		return (1);
	}
	if (simulation_initialisation(data.num_coders, &coders,
			&dongles, &data) != 0)
		return (1);
	ret = run_simulation(&data, coders, data.num_coders);
	cleanup(data.num_coders, dongles, &data, coders);
	return (ret);
}
