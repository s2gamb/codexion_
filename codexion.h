/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: segambar <serge_gamb@yahoo.com>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/28 16:07:25 by segambar          #+#    #+#             */
/*   Updated: 2026/12/28 16:07:28 by segambar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H

# define CODEXION_H

# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <limits.h>
# include <pthread.h>
# include <unistd.h>
# include <sys/time.h>
# include <time.h>

# define FIFO 0
# define EDF 1

typedef struct s_coder	t_coder;
typedef struct timeval	t_time;
typedef struct s_dongle	t_dongle;
typedef struct timespec	t_ts;
typedef struct s_queue	t_queue;

typedef struct s_simulation_data
{
	struct timeval	start_time;
	pthread_mutex_t	log_mutex;
	int				stop;
	int				num_coders;
	int				time_to_burnout;
	int				time_to_compile;
	int				time_to_debug;
	int				time_to_refactor;
	int				number_of_compiles_required;
	int				dongle_cooldown;
	int				scheduler;
	t_coder			*coders;
	t_dongle		*dongles;
}	t_sim;

struct s_coder
{
	pthread_t		thread_id;
	int				cid;
	t_dongle		*first_dongle;
	t_dongle		*second_dongle;
	pthread_mutex_t	state_mutex;
	struct timeval	last_compile_time;
	int				compile_count;
	t_sim			*global;
};

typedef struct s_req
{
	int		cid;
	long	key;
	long	seq;
}	t_req;

struct s_queue
{
	t_req	heap[2];
	int		size;
	long	next_seq;
};

struct s_dongle
{
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	int				in_use;
	long			available_at_ms;
	t_queue			queue;
};

void	lock(pthread_mutex_t *mutex);
void	unlock(pthread_mutex_t *mutex);
long	time_sub(struct timeval now, struct timeval was);
int		sim_term(t_sim *data);
void	set_stop(t_sim *data);

void	log_event(char *msg, int wid, t_sim *data);
void	log_burnout(t_sim *ctx, int id);
int		was_awaken(int msec, t_sim *data);
void	wake_all_dongles(t_sim *ctx);

void	*coder_routine(void *arg);
void	*monitoring_routine(void *arg);

int		init_coders(t_coder *coders, int tnum, t_dongle *dongles, t_sim *data);
int		run_coder_threads(t_coder *coders, int tnum);
int		join_coders_threads(t_coder *coders, int tnum);

int		push(t_queue *q, int cid, long key, int scheduler);
int		pop(t_queue *q);
int		remove_from_queue(t_queue *queue, int cid);

void	sift_down(t_queue *q);
int		is_first(t_queue *q, int cid);
void	sift_up(t_queue *q);
int		req_less(t_req a, t_req b);
void	swap(t_req *a, t_req *b);

long	now_ms(void);
int		acquire_dongle(t_dongle *d, t_sim *ctx, t_coder *coder);
void	release_dongle(t_dongle *d, t_sim *ctx);

void	cleanup_after_dongles(int tnum, t_dongle *dongles, t_sim *data);
void	cleanup(int tnum, t_dongle *dongles, t_sim *data, t_coder *coders);
int		init_dongles(int tnum, t_dongle *dongles);
int		simulation_preparation(int tnum, t_coder **coders,
			t_dongle **dongles, t_sim *data);
int		simulation_initialisation(int tnum, t_coder **coders,
			t_dongle **dongles, t_sim *data);

int		my_atoi(char *str);
int		parse_ge_zero(char *arg, int *destination);
int		parse_gt_zero(char *arg, int *destination);
int		parse_scheduler(char *arg, int *scheduler);
int		parse_args(int argc, char **argv, t_sim *data);

#endif
