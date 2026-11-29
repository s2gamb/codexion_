#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <pthread.h>
#include <unistd.h>

typedef struct thread_info
{
	pthread_t		thread_id;
	int				thread_num;
	pthread_mutex_t	*left_dongle;
	pthread_mutex_t	*right_dongle;
	pthread_mutex_t	*log_mutex;
} coder;

void	log_(char *msg, int wid, pthread_mutex_t *log_mutex)
{
	pthread_mutex_lock(log_mutex);
	printf("%d %s\n", wid, msg);
	pthread_mutex_unlock(log_mutex);
}

void	*worker(void *arg)
{
	coder *worker = (coder *)arg;

	log_("Hello from worker", worker->thread_num, worker->log_mutex);
	pthread_mutex_lock(worker->left_dongle);
	pthread_mutex_lock(worker->right_dongle);
	usleep(150000);
	log_("Feh, it was a good sleep", worker->thread_num, worker->log_mutex);
	pthread_mutex_unlock(worker->left_dongle);
	pthread_mutex_unlock(worker->right_dongle);
	usleep(250000);
	log_("Goodby", worker->thread_num, worker->log_mutex);
	return NULL;
}

int	run(struct thread_info *tinfo, int tnum, pthread_mutex_t *dongles, pthread_mutex_t *log_mutex)
{
	int	i = 0;

	while (i < tnum)
	{
		tinfo[i].thread_num = 1 + i;
		tinfo[i].left_dongle = &dongles[i];
		tinfo[i].right_dongle = &dongles[(i + 1) % tnum];
		tinfo[i].log_mutex = log_mutex;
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

	tinfo = calloc(tnum, sizeof(struct thread_info));
	if (tinfo == NULL)
		exit(1);
	dongles = calloc(tnum, sizeof(pthread_mutex_t));
	if (dongles == NULL)
		exit(1);
	pthread_mutex_init(&log_mutex, NULL);
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_init(&dongles[i], NULL);
		// dongles[i] = PTHREAD_MUTEX_INITIALIZER;
	}
	run(tinfo, tnum, dongles, &log_mutex);
	wait(tinfo, tnum);
	for (int i = 0; i < tnum; i++) {
		pthread_mutex_destroy(&dongles[i]);
	}
	pthread_mutex_destroy(&log_mutex);
	free(dongles);
	free(tinfo);
	return (0);
}
