#ifndef CODEXION_H

# define CODEXION_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <limits.h>
# include <pthread.h>
# include <unistd.h>
# include <sys/time.h>

typedef struct s_simulation_data {
	struct timeval	sim_start_time;
	pthread_mutex_t	log_mutex;
	pthread_mutex_t	stop_mutex;
	int				stop_flag;
} t_sim_data;

typedef struct s_thread_info
{
	pthread_t		thread_id;
	int				thread_num;
	pthread_mutex_t	*first_dongle;
	pthread_mutex_t	*second_dongle;
	t_sim_data	*global_data;
} t_coder;

#endif
