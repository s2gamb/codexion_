#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <pthread.h>

struct thread_info
{
	pthread_t	thread_id;
	int			thread_num;
};

void	*worker(void *arg)
{
	struct thread_info *info;

	info = arg;
	printf("Hello from worker %d\n", info->thread_num);
	return NULL;
}

int	main(void)
{
	int	tnum = 3;
	int	i = 0;
	struct thread_info	*tinfo;

	tinfo = calloc(tnum, sizeof(struct thread_info));
	if (tinfo == NULL)
		exit(1);
	while (i < tnum)
	{
		tinfo[i].thread_num = 1 + i;
		if (pthread_create(
			&tinfo[i].thread_id,		// то куда положить thread_id
			NULL,						// NULL for default arg parameters
			&worker,					// function to call
			&tinfo[i]					// arguments
		) != 0)
			exit(1);
		i++;
	}
	while (i--)
		if (pthread_join(tinfo[i].thread_id, NULL) != 0)
			exit(1);
	free(tinfo);
	return (0);
}
