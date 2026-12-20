#include "codexion.h"

int	check_all_digits(char *str)
{
	size_t	l;
	size_t	i;

	l = strlen(str);
	if (l == 0)
		return (1);
	i = 0;
	while (i < l)
	{
		if (str[i] < '0' || str[i] > '9')
			return (1);
		i++;
	}
	return (0);
}

long	my_atol(char *str)
{
	long	num;
	size_t	i;
	size_t	l;

	num = 0;
	i = 0;
	l = strlen(str);
	while (i < l)
	{
		if (num > (INT_MAX - (str[i] - '0')) / 10)
			return (-1);
		num = num * 10 + str[i] - '0';
		i++;
	}
	return (num);
}

int	parse_gt_zero(char *arg, int *destination)
{
	long	num;

	if (check_all_digits(arg) != 0)
		return (1);
	num = my_atol(arg);
	if (num <= 0 || num > INT_MAX)
		return (1);
	*destination = (int)num;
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
	if (argc == 1)
	{
		data->time_to_burnout = 750;
		data->time_to_compile = 250;
		data->time_to_debug = 150;
		data->time_to_refactor = 200;
		data->number_of_compiles_required = 3;
		data->num_coders = 3;
		data->scheduler = FIFO;
		return (0);
	}
	if (argc != 8)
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
	if (parse_scheduler(argv[7], &data->scheduler) != 0)
		return (1);
	return (0);
}
