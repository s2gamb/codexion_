#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

struct sim_data {
	struct timeval	sim_start_time;
	pthread_mutex_t	*log_mutex;
};

typedef struct thread_info
{
	pthread_t		thread_id;
	int				thread_num;
	pthread_mutex_t	*left_dongle;
	pthread_mutex_t	*right_dongle;
	struct sim_data	*global_data;
} coder;

void	log_(char *msg, int wid, struct sim_data *simulation)
{
	struct timeval	current_time;
	int				sec_delta;
	int				msec_delta;

	gettimeofday(&current_time, NULL);
	sec_delta = current_time.tv_sec - simulation->sim_start_time.tv_sec;
	msec_delta = sec_delta * 1000 + (current_time.tv_usec - simulation->sim_start_time.tv_usec) / 1000;
	pthread_mutex_lock(simulation->log_mutex);
	printf("%d %d %s\n", msec_delta, wid, msg);
	pthread_mutex_unlock(simulation->log_mutex);
}

void	*worker(void *arg)
{
	coder *worker = (coder *)arg;

	log_("Hello from worker", worker->thread_num, worker->global_data);
	pthread_mutex_lock(worker->left_dongle);
	pthread_mutex_lock(worker->right_dongle);
	usleep(150000);
	log_("Feh, it was a good sleep", worker->thread_num, worker->global_data);
	pthread_mutex_unlock(worker->left_dongle);
	pthread_mutex_unlock(worker->right_dongle);
	usleep(250000);
	log_("Goodby", worker->thread_num, worker->global_data);
	return NULL;
}

int	init_tinfo(
		struct thread_info *tinfo,
		int tnum,
		pthread_mutex_t *dongles,
		struct sim_data *global_data)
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

int	wait(struct thread_info *tinfo, int tnum)
{
	while (tnum--)
		if (pthread_join(tinfo[tnum].thread_id, NULL) != 0)
			return (1);
	return (0);
}

int	main(void)
{
	int	tnum = 3;
	struct thread_info	*tinfo;
	pthread_mutex_t		*dongles;
	pthread_mutex_t		log_mutex;
	struct sim_data		global_data;

	tinfo = calloc(tnum, sizeof(struct thread_info));
	if (tinfo == NULL)
		exit(1);
	dongles = calloc(tnum, sizeof(pthread_mutex_t));
	if (dongles == NULL)
		exit(1);
	pthread_mutex_init(&log_mutex, NULL);
	global_data.log_mutex = &log_mutex;
	gettimeofday(&global_data.sim_start_time, NULL);
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_init(&dongles[i], NULL);
	}
	init_tinfo(tinfo, tnum, dongles, &global_data);
	run(tinfo, tnum);
	wait(tinfo, tnum);
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_destroy(&dongles[i]);
	}
	pthread_mutex_destroy(&log_mutex);
	free(dongles);
	free(tinfo);
	return (0);
}
