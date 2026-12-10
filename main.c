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
	pthread_mutex_t	*left_dongle;
	pthread_mutex_t	*right_dongle;
	simulation_data	*global_data;
} coder;

void	log_(char *msg, int wid, simulation_data *simulation)
{
	struct timeval	current_time;
	long	sec_delta;
	long	msec_delta;
	long	usec_delta;

	pthread_mutex_lock(&simulation->log_mutex);
	gettimeofday(&current_time, NULL);
	sec_delta = current_time.tv_sec - simulation->sim_start_time.tv_sec;
	usec_delta = current_time.tv_usec - simulation->sim_start_time.tv_usec;
	msec_delta = sec_delta * 1000 + usec_delta / 1000;
	printf("%ld %d %s\n", msec_delta, wid, msg);
	pthread_mutex_unlock(&simulation->log_mutex);
}

int	smart_sleep(int msec, simulation_data *data)
{
	int	msec_sleeped;

	msec_sleeped = 0;
	while (msec_sleeped < msec)
	{
		msec_sleeped += 3;  //TODO: write get_time_ms() helper
		usleep(3000);
		pthread_mutex_lock(&data->stop_mutex);
		if (data->stop_flag)
		{
			pthread_mutex_unlock(&data->stop_mutex);
			return (1);
		}
		pthread_mutex_unlock(&data->stop_mutex);
	}
	return (0);
}

void	*worker(void *arg)
{
	coder *worker = (coder *)arg;

	log_("Hello from worker", worker->thread_num, worker->global_data);
	pthread_mutex_lock(worker->left_dongle);  //TODO: grab first dongle
	pthread_mutex_lock(worker->right_dongle);
	if (smart_sleep(150, worker->global_data))
	{
		pthread_mutex_unlock(worker->left_dongle);
		pthread_mutex_unlock(worker->right_dongle);
		return NULL;
	}
	log_("Feh, it was a good sleep", worker->thread_num, worker->global_data);
	pthread_mutex_unlock(worker->left_dongle);
	pthread_mutex_unlock(worker->right_dongle);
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
		tinfo[i].left_dongle = &dongles[i];
		tinfo[i].right_dongle = &dongles[(i + 1) % tnum];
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
			&worker,					// function to call
			&tinfo[i]					// arguments
		) != 0)
			return (1);
		i++;
	}
	return (0);
}

int	join_coders_threads(struct thread_info *tinfo, int tnum)
{
	while (tnum--)
		if (pthread_join(tinfo[tnum].thread_id, NULL) != 0)
			return (1);
	return (0);
}

int	main(void)
{
	int	tnum = 3;  // TODO: 1 coder case
	struct thread_info	*tinfo;
	pthread_mutex_t		*dongles;
	simulation_data 	global_data;
	pthread_t			monitoring_thread_id;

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
	run(tinfo, tnum);  // check return code
	pthread_create(&monitoring_thread_id, NULL, &monitoring_routine, &global_data);
	pthread_join(monitoring_thread_id, NULL);
	join_coders_threads(tinfo, tnum);
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_destroy(&dongles[i]);
	}
	pthread_mutex_destroy(&global_data.stop_mutex);
	pthread_mutex_destroy(&global_data.log_mutex);
	free(dongles);
	free(tinfo);
	return (0);
}
