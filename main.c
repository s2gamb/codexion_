#include "codexion.h"

long	time_sub(struct timeval now, struct timeval was)
{
	long sec_delta = now.tv_sec - was.tv_sec;
	long usec_delta = now.tv_usec - was.tv_usec;
	return ((sec_delta * 1000000L + usec_delta) / 1000L);
}

int	is_stopped(t_sim_data *data)
{
	int	stop;

	pthread_mutex_lock(&data->stop_mutex);
	stop = data->stop_flag;
	pthread_mutex_unlock(&data->stop_mutex);
	return (stop);
}

void	set_stop(t_sim_data *data)
{
	pthread_mutex_lock(&data->stop_mutex);
	data->stop_flag = 1;
	pthread_mutex_unlock(&data->stop_mutex);
}

void	log_(char *msg, int wid, t_sim_data *simulation)
{
	struct timeval	current_time;
	long	msec_delta;

	pthread_mutex_lock(&simulation->log_mutex);
	gettimeofday(&current_time, NULL);
	msec_delta = time_sub(current_time, simulation->sim_start_time);
	if (!is_stopped(simulation))
		printf("%ld %d %s\n", msec_delta, wid, msg);
	pthread_mutex_unlock(&simulation->log_mutex);
}

int	smart_sleep(int msec, t_sim_data *data)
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

	log_("Hello from worker", worker->thread_num, worker->global_data);
	pthread_mutex_lock(worker->first_dongle);
	pthread_mutex_lock(worker->second_dongle);
	if (smart_sleep(150, worker->global_data))
	{
		pthread_mutex_unlock(worker->first_dongle);
		pthread_mutex_unlock(worker->second_dongle);
		return NULL;
	}
	log_("Feh, it was a good sleep", worker->thread_num, worker->global_data);
	pthread_mutex_unlock(worker->first_dongle);
	pthread_mutex_unlock(worker->second_dongle);
	if (smart_sleep(250, worker->global_data))
		return NULL;
	log_("Goodbye", worker->thread_num, worker->global_data);
	return NULL;
}

void	*monitoring_routine(void *arg)
{
	t_sim_data	*global_data = (t_sim_data *)arg;

	usleep(420000);
	set_stop(global_data);
	return (NULL);
}

int	init_coders(
		t_coder *coders,
		int tnum,
		pthread_mutex_t *dongles,
		t_sim_data *global_data)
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
		coders[i].global_data = global_data;
		if (pthread_mutex_init(&coders[i].state_mutex, NULL) != 0)
			return (i);
		coders[i].last_compile_start = global_data->sim_start_time;
		coders[i].compile_count = 0;
		i++;
	}
	return (0);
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

void	cleanup_after_dongles(int tnum, pthread_mutex_t *dongles, t_sim_data *global_data,
		t_coder *coders)
{
	for (int i = 0; i < tnum; i++)
		pthread_mutex_destroy(&dongles[i]);
	pthread_mutex_destroy(&global_data->stop_mutex);
	pthread_mutex_destroy(&global_data->log_mutex);
	free(dongles);
	free(coders);
}

void	cleanup(int tnum, pthread_mutex_t *dongles, t_sim_data *global_data,
		t_coder *coders)
{
	for (int i = 0; i < tnum; i++)
		pthread_mutex_destroy(&coders[i].state_mutex);
	for (int i = 0; i < global_data->num_coders; i++)
		pthread_mutex_destroy(&dongles[i]);
	pthread_mutex_destroy(&global_data->stop_mutex);
	pthread_mutex_destroy(&global_data->log_mutex);
	free(dongles);
	free(coders);
}

int	simulation_initialisation(int tnum, t_coder **coders, pthread_mutex_t **dongles,
		t_sim_data *global_data)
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
	if (pthread_mutex_init(&global_data->log_mutex, NULL) != 0)
	{
		free(*dongles);
		free(*coders);
		return (1);
	}
	if (pthread_mutex_init(&global_data->stop_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&global_data->log_mutex);
		free(*dongles);
		free(*coders);
		return (1);
	}
	i = 0;
	while (i < tnum)
	{
		if (pthread_mutex_init(&(*dongles)[i], NULL) != 0)
		{
			cleanup_after_dongles(i, *dongles, global_data, *coders);
			return (1);
		}
		i++;
	}
	global_data->stop_flag = 0;
	gettimeofday(&global_data->sim_start_time, NULL);
	i = init_coders(*coders, tnum, *dongles, global_data);
	if (i != 0)
	{
		while (i--)
			pthread_mutex_destroy(&coders[i]->state_mutex);
		cleanup(tnum, *dongles, global_data, *coders);
		return (1);
	}
	global_data->coders = *coders;
	global_data->num_coders = tnum;
	return (0);
}

int	main(void)
{
	int				tnum = 3;
	int				started;
	int				ret = 0;
	t_coder			*coders;
	pthread_mutex_t	*dongles;
	t_sim_data		global_data;
	pthread_t		monitoring_thread_id;

	if (tnum <= 1)
		return (1);
	if (simulation_initialisation(tnum, &coders, &dongles, &global_data) != 0)
		return (1);
	global_data.time_to_burnout = 750;
	global_data.time_to_compile = 250;
	global_data.time_to_debug = 150;
	global_data.time_to_refactor = 200;
	global_data.number_of_compiles_required = 3;
	started = run_coder_threads(coders, tnum);
	if (started != tnum || pthread_create(&monitoring_thread_id, NULL,
			&monitoring_routine, &global_data) != 0)
	{
		set_stop(&global_data);
		ret = 1;
	}
	else if (pthread_join(monitoring_thread_id, NULL) != 0)
	{
		set_stop(&global_data);
		ret = 1;
	}
	if (join_coders_threads(coders, started) != 0)
		ret = 1;
	cleanup(tnum, dongles, &global_data, coders);
	return (ret);
}
