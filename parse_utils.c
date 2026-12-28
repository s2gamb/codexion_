/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse_utils.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 16:07:42 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 16:07:43 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	my_atoi(char *str)
{
	long	num;
	size_t	i;
	size_t	l;

	num = 0;
	i = 0;
	l = strlen(str);
	if (l == 0)
		return (-1);
	while (i < l)
	{
		if (str[i] < '0' || str[i] > '9')
			return (-1);
		if (num > (INT_MAX - (str[i] - '0')) / 10)
			return (-1);
		num = num * 10 + str[i] - '0';
		i++;
	}
	return (num);
}

int	parse_ge_zero(char *arg, int *destination)
{
	int	num;

	num = my_atoi(arg);
	if (num < 0)
		return (1);
	*destination = num;
	return (0);
}

int	parse_gt_zero(char *arg, int *destination)
{
	int	num;

	num = my_atoi(arg);
	if (num <= 0)
		return (1);
	*destination = num;
	return (0);
}

int	parse_scheduler(char *arg, int *scheduler)
{
	if (strcmp(arg, "fifo") == 0)
	{
		*scheduler = FIFO;
		return (0);
	}
	if (strcmp(arg, "edf") == 0)
	{
		*scheduler = EDF;
		return (0);
	}
	return (1);
}

int	parse_args(int argc, char **argv, t_sim *data)
{
	if (argc != 9)
		return (1);
	if (parse_gt_zero(argv[1], &data->num_coders) != 0)
		return (1);
	if (parse_gt_zero(argv[2], &data->time_to_burnout) != 0)
		return (1);
	if (parse_gt_zero(argv[3], &data->time_to_compile) != 0)
		return (1);
	if (parse_gt_zero(argv[4], &data->time_to_debug) != 0)
		return (1);
	if (parse_gt_zero(argv[5], &data->time_to_refactor) != 0)
		return (1);
	if (parse_gt_zero(argv[6], &data->number_of_compiles_required) != 0)
		return (1);
	if (parse_ge_zero(argv[7], &data->dongle_cooldown) != 0)
		return (1);
	if (parse_scheduler(argv[8], &data->scheduler) != 0)
		return (1);
	return (0);
}
