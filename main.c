#include "codexion.h"

long	time_sub(struct timeval now, struct timeval was)
{
	long sec_delta = now.tv_sec - was.tv_sec;
	long usec_delta = now.tv_usec - was.tv_usec;
	return ((sec_delta * 1000000L + usec_delta) / 1000L);
}

int	is_stopped(t_sim *data)
{
	int	stop;

	pthread_mutex_lock(&data->stop_mutex);
	stop = data->stop_flag;
	pthread_mutex_unlock(&data->stop_mutex);
	return (stop);
}

void	set_stop(t_sim *data)
{
	pthread_mutex_lock(&data->stop_mutex);
	data->stop_flag = 1;
	pthread_mutex_unlock(&data->stop_mutex);
}

void	log_(char *msg, int wid, t_sim *data)
{
	struct timeval	current_time;
	long	msec_delta;

	pthread_mutex_lock(&data->log_mutex);
	gettimeofday(&current_time, NULL);
	msec_delta = time_sub(current_time, data->start_time);
	if (!is_stopped(data))
		printf("%ld %d %s\n", msec_delta, wid, msg);
	pthread_mutex_unlock(&data->log_mutex);
}

int	smart_sleep(int msec, t_sim *data)
{
	struct timeval	time;
	struct timeval	now;

	gettimeofday(&time, NULL);
	now = time;
	while (time_sub(now, time) < msec)
	{
		if (is_stopped(data))
			return (1);
		usleep(250);
		gettimeofday(&now, NULL);
	}
	return (0);
}

void	*worker_routine(void *arg)
{
	t_coder *worker = (t_coder *)arg;

	pthread_mutex_lock(worker->first_dongle);
	log_("has taken a dongle", worker->thread_num, worker->global);
	pthread_mutex_lock(worker->second_dongle);
	log_("has taken a dongle", worker->thread_num, worker->global);
	pthread_mutex_lock(&worker->state_mutex);
	gettimeofday(&worker->last_compile_time, NULL);
	pthread_mutex_unlock(&worker->state_mutex);
	log_("is compiling", worker->thread_num, worker->global);
	if (smart_sleep(worker->global->time_to_compile, worker->global))
	{
		pthread_mutex_unlock(worker->first_dongle);
		pthread_mutex_unlock(worker->second_dongle);
		return NULL;
	}
	pthread_mutex_lock(&worker->state_mutex);
	worker->compile_count += 1;
	pthread_mutex_unlock(&worker->state_mutex);
	pthread_mutex_unlock(worker->first_dongle);
	pthread_mutex_unlock(worker->second_dongle);
	log_("is debagging", worker->thread_num, worker->global);
	if (smart_sleep(worker->global->time_to_compile, worker->global))
		return NULL;
	log_("is refactoring", worker->thread_num, worker->global);
	if (smart_sleep(worker->global->time_to_refactor, worker->global))
		return NULL;
	return NULL;
}

void	*monitoring_routine(void *arg)
{
	t_sim	*data = (t_sim *)arg;

	usleep(420000);
	set_stop(data);
	return (NULL);
}

int	init_coders(
		t_coder *coders,
		int tnum,
		pthread_mutex_t *dongles,
		t_sim *data)
{
	int	i = 0;

	while (i < tnum)
	{
		coders[i].thread_num = 1 + i;
		if (i != 0)
		{
			coders[i].first_dongle = &dongles[i];
			coders[i].second_dongle = &dongles[(i + 1) % tnum];
		}
		else
		{
			coders[i].second_dongle = &dongles[i];
			coders[i].first_dongle = &dongles[(i + 1) % tnum];
		}
		coders[i].global = data;
		if (pthread_mutex_init(&coders[i].state_mutex, NULL) != 0)
			return (i);
		coders[i].last_compile_time = data->start_time;
		coders[i].compile_count = 0;
		i++;
	}
	return (i);
}

int	run_coder_threads(t_coder *coders, int tnum)
{
	int i = 0;

	while (i < tnum)
	{
		if (pthread_create(
			&coders[i].thread_id,	// то куда положить pthread_t
			NULL,			// NULL for default arg parameters
			&worker_routine,	// function to call
			&coders[i]		// arguments
		) != 0)
			return (i);
		i++;
	}
	return (i);
}

int	join_coders_threads(t_coder *coders, int tnum)
{
	int	ret = 0;

	while (tnum--)
	{
		if (pthread_join(coders[tnum].thread_id, NULL) != 0)
			ret = 1;
	}
	return (ret);
}

void	cleanup_after_dongles(int tnum, pthread_mutex_t *dongles, t_sim *data)
{
	for (int i = 0; i < tnum; i++)
		pthread_mutex_destroy(&dongles[i]);
	pthread_mutex_destroy(&data->stop_mutex);
	pthread_mutex_destroy(&data->log_mutex);
	free(dongles);
}

void	cleanup(int tnum, pthread_mutex_t *dongles, t_sim *data,
		t_coder *coders)
{
	for (int i = 0; i < tnum; i++)
		pthread_mutex_destroy(&coders[i].state_mutex);
	for (int i = 0; i < data->num_coders; i++)
		pthread_mutex_destroy(&dongles[i]);
	pthread_mutex_destroy(&data->stop_mutex);
	pthread_mutex_destroy(&data->log_mutex);
	free(dongles);
	free(coders);
}

int	init_dongles(int tnum, pthread_mutex_t *dongles)
{
	int	i;

	i = 0;
	while (i < tnum)
	{
		if (pthread_mutex_init(&dongles[i], NULL) != 0)
			return (i);
		i++;
	}
	return (i);
}

int	simulation_preparation(int tnum, t_coder **coders, pthread_mutex_t **dongles, t_sim *data)
{
	int	i;

	*coders = malloc(tnum * sizeof(t_coder));
	if (*coders == NULL)
		return (1);
	*dongles = malloc(tnum * sizeof(pthread_mutex_t));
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
	if (pthread_mutex_init(&data->stop_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&data->log_mutex);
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

int	simulation_initialisation(int tnum, t_coder **coders, pthread_mutex_t **dongles, t_sim *data)
{
	int	i;

	if (simulation_preparation(tnum, coders, dongles, data) != 0)
		return (1);
	data->coders = *coders;
	data->stop_flag = 0;
	gettimeofday(&data->start_time, NULL);
	i = init_coders(*coders, tnum, *dongles, data);
	if (i != tnum)
	{
		cleanup(i, *dongles, data, *coders);
		return (1);
	}
	return (0);
}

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
		if (num > INT_MAX)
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

int	main(int argc, char **argv)
{
	int				tnum;
	int				started;
	int				ret = 0;
	t_coder				*coders;
	pthread_mutex_t			*dongles;
	t_sim				data;
	pthread_t			monitoring_thread_id;

	if (parse_args(argc, argv, &data) != 0)
	{
		fprintf(stderr, "Bad input\n");
		return (1);
	}
	tnum = data.num_coders;
	if (tnum <= 1)
		return (1);
	if (simulation_initialisation(tnum, &coders, &dongles, &data) != 0)
		return (1);
	started = run_coder_threads(coders, tnum);
	if (started != tnum || pthread_create(&monitoring_thread_id, NULL,
			&monitoring_routine, &data) != 0)
	{
		set_stop(&data);
		ret = 1;
	}
	else if (pthread_join(monitoring_thread_id, NULL) != 0)
	{
		set_stop(&data);
		ret = 1;
	}
	if (join_coders_threads(coders, started) != 0)
		ret = 1;
	cleanup(tnum, dongles, &data, coders);
	return (ret);
}
