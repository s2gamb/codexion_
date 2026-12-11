#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

typedef struct sim_data {
	struct timeval	sim_start_time;
	pthread_mutex_t	log_mutex;
	pthread_mutex_t	stop_mutex;
	int				stop_flag;
} simulation_data;

typedef struct thread_info
{
	pthread_t		thread_id;
	int				thread_num;
	pthread_mutex_t	*first_dongle;
	pthread_mutex_t	*second_dongle;
	simulation_data	*global_data;
} coder;

long time_sub(struct timeval now, struct timeval was)
{
	long sec_delta = now.tv_sec - was.tv_sec;
	long usec_delta = now.tv_usec - was.tv_usec;
	return ((sec_delta * 1000000L + usec_delta) / 1000L);
}

int	is_stopped(simulation_data *data)
{
	int	stop;

	pthread_mutex_lock(&data->stop_mutex);
	stop = data->stop_flag;
	pthread_mutex_unlock(&data->stop_mutex);
	return (stop);
}

void	log_(char *msg, int wid, simulation_data *simulation)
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

int	smart_sleep(int msec, simulation_data *data)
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
	coder *worker = (coder *)arg;

	log_("Hello from worker", worker->thread_num, worker->global_data);
	pthread_mutex_lock(worker->first_dongle);  //TODO: grab first dongle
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
	simulation_data	*global_data = (simulation_data *)arg;
	usleep(420000);
	pthread_mutex_lock(&global_data->stop_mutex);
	global_data->stop_flag = 1;
	pthread_mutex_unlock(&global_data->stop_mutex);
	return NULL;
}

int	init_tinfo(
		struct thread_info *tinfo,
		int tnum,
		pthread_mutex_t *dongles,
		simulation_data *global_data)
{
	int	i = 0;

	while (i < tnum)
	{
		tinfo[i].thread_num = 1 + i;
		if (i != 0)
		{
			tinfo[i].first_dongle = &dongles[i];
			tinfo[i].second_dongle = &dongles[(i + 1) % tnum];
		}
		else
		{
			tinfo[i].second_dongle = &dongles[i];
			tinfo[i].first_dongle = &dongles[(i + 1) % tnum];
		}
		tinfo[i].global_data = global_data;
		i++;
	}
	return (0);
}

int run(struct thread_info *tinfo, int tnum)
{
	int i = 0;

	while (i < tnum)
	{
		if (pthread_create(
			&tinfo[i].thread_id,		// то куда положить pthread_t
			NULL,						// NULL for default arg parameters
			&worker_routine,			// function to call
			&tinfo[i]					// arguments
		) != 0)
			return (i);
		i++;
	}
	return (i);
}

int	join_coders_threads(struct thread_info *tinfo, int tnum)
{
	while (tnum--)
		if (pthread_join(tinfo[tnum].thread_id, NULL) != 0)
			return (1);
	return (0);
}

void cleanup(int tnum, pthread_mutex_t *dongles, simulation_data *global_data,
		coder *tinfo)
{
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_destroy(&dongles[i]);
	}
	pthread_mutex_destroy(&global_data->stop_mutex);
	pthread_mutex_destroy(&global_data->log_mutex);
	free(dongles);
	free(tinfo);
}

int	main(void)
{
	int	tnum = 3;
	struct thread_info	*tinfo;
	pthread_mutex_t		*dongles;
	simulation_data 	global_data;
	pthread_t			monitoring_thread_id;

	if (tnum <= 1)
		return (1);
	tinfo = calloc(tnum, sizeof(struct thread_info));
	if (tinfo == NULL)
		exit(1);
	dongles = calloc(tnum, sizeof(pthread_mutex_t));
	if (dongles == NULL)
		exit(1);
	pthread_mutex_init(&global_data.log_mutex, NULL);
	pthread_mutex_init(&global_data.stop_mutex, NULL);
	global_data.stop_flag = 0;
	gettimeofday(&global_data.sim_start_time, NULL);
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_init(&dongles[i], NULL);
	}
	init_tinfo(tinfo, tnum, dongles, &global_data);
	int thread_started = run(tinfo, tnum);
	if (thread_started != tnum)
	{
		pthread_mutex_lock(&global_data.stop_mutex);
		global_data.stop_flag = 1;
		pthread_mutex_unlock(&global_data.stop_mutex);
		join_coders_threads(tinfo, thread_started);
		cleanup(tnum, dongles, &global_data, tinfo);
		return (1);
	}
	if (pthread_create(&monitoring_thread_id, NULL, &monitoring_routine, &global_data) != 0)
	{
		pthread_mutex_lock(&global_data.stop_mutex);
		global_data.stop_flag = 1;
		pthread_mutex_unlock(&global_data.stop_mutex);
		join_coders_threads(tinfo, tnum);
		cleanup(tnum, dongles, &global_data, tinfo);
		return (1);
	}
	pthread_join(monitoring_thread_id, NULL);
	join_coders_threads(tinfo, tnum);
	cleanup(tnum, dongles, &global_data, tinfo);
	return (0);
}
