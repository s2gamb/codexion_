#include "codexion.h"

void	log_event(char *msg, int wid, t_sim *data)
{
	long		msec_delta;
	t_time		now;

	lock(&data->log_mutex);
	if (data->stop != 0)
	{
		unlock(&data->log_mutex);
		return ;
	}
	gettimeofday(&now, NULL);
	msec_delta = time_sub(now, data->start_time);
	printf("%ld %d %s\n", msec_delta, wid, msg);
	unlock(&data->log_mutex);
}

void	log_burnout(t_sim *ctx, int id)
{
	t_time	now;

	lock(&ctx->log_mutex);
	gettimeofday(&now, NULL);
	long timestamp = time_sub(now, ctx->start_time);
	if (!ctx->stop)
	{
		ctx->stop = 1;
		printf("%ld, %d %s\n", timestamp, id, "burned out");
	}
	unlock(&ctx->log_mutex);
}

int	was_awaken(int msec, t_sim *data)
{
	struct timeval	time;
	struct timeval	now;

	gettimeofday(&time, NULL);
	now = time;
	while (time_sub(now, time) < msec)
	{
		if (simulation_termination(data))
			return (1);
		usleep(250);
		gettimeofday(&now, NULL);
	}
	return (0);
}
