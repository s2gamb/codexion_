#ifndef CODEXION_H

# define CODEXION_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <limits.h>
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
	int				stop;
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

void	lock(pthread_mutex_t *mutex);
void	unlock(pthread_mutex_t *mutex);
long	time_sub(struct timeval now, struct timeval was);
int	simulation_termination(t_sim *data);
void	set_stop(t_sim *data);

void	log_event(char *msg, int wid, t_sim *data);
void	log_burnout(t_sim *ctx, int id);
int	was_awaken(int msec, t_sim *data);

void	*coder_routine(void *arg);
void	*monitoring_routine(void *arg);

int	init_coders(t_coder *coders, int tnum, pthread_mutex_t *dongles, t_sim *data);
int	run_coder_threads(t_coder *coders, int tnum);
int	join_coders_threads(t_coder *coders, int tnum);

void	cleanup_after_dongles(int tnum, pthread_mutex_t *dongles, t_sim *data);
void	cleanup(int tnum, pthread_mutex_t *dongles, t_sim *data, t_coder *coders);
int	init_dongles(int tnum, pthread_mutex_t *dongles);
int	simulation_preparation(int tnum, t_coder **coders, pthread_mutex_t **dongles, t_sim *data);
int	simulation_initialisation(int tnum, t_coder **coders, pthread_mutex_t **dongles, t_sim *data);

int	check_all_digits(char *str);
long	my_atol(char *str);
int	parse_gt_zero(char *arg, int *destination);
int	parse_scheduler(char *arg, int *scheduler);
int	parse_args(int argc, char **argv, t_sim *data);

#endif
