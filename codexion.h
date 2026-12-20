#ifndef CODEXION_H

# define CODEXION_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <limits.h>
# include <errno.h>
# include <pthread.h>
# include <unistd.h>
# include <sys/time.h>

# define FIFO 0
# define EDF  1

typedef struct s_coder	t_coder;
typedef struct timeval	t_time;

typedef struct s_simulation_data
{
	struct timeval			start_time;
	pthread_mutex_t			log_mutex;
	pthread_mutex_t			stop_mutex;
	int				stop_flag;
	int				num_coders;
	int				time_to_burnout;
	int				time_to_compile;
	int				time_to_debug;
	int				time_to_refactor;
	int				number_of_compiles_required;
	int				scheduler;
	t_coder				*coders;
}	t_sim;

struct s_coder
{
	pthread_t			thread_id;
	int				cid;
	pthread_mutex_t			*first_dongle;
	pthread_mutex_t			*second_dongle;
	pthread_mutex_t			state_mutex;
	struct timeval			last_compile_time;
	int				compile_count;
	t_sim				*global;
};

#endif
