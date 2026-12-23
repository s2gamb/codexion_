#include "codexion.h"

long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000L + tv.tv_usec / 1000L);
}

t_ts	ms_to_timespec(long ms)
{
	struct timespec	ts;

	ts.tv_sec = ms / 1000L;
	ts.tv_nsec = (ms % 1000L) * 1000000L;
	return (ts);
}

int	acquire_dongle(t_dongle *d, t_sim *ctx, int cid)
{
	struct timespec	abstime;

	lock(&d->mutex);
	while (!sim_term(ctx) && (d->in_use || now_ms() < d->available_at_ms))
	{
		if (d->in_use)
			pthread_cond_wait(&d->cond, &d->mutex);
		else
		{
			abstime = ms_to_timespec(d->available_at_ms);
			pthread_cond_timedwait(&d->cond, &d->mutex, &abstime);
		}
	}
	if (sim_term(ctx))
	{
		unlock(&d->mutex);
		return (0);
	}
	d->in_use = 1;
	unlock(&d->mutex);
	log_event("has taken a dongle", cid, ctx);
	return (1);
}

void	release_dongle(t_dongle *d, t_sim *ctx)
{
	lock(&d->mutex);
	d->in_use = 0;
	d->available_at_ms = now_ms() + ctx->dongle_cooldown;
	pthread_cond_broadcast(&d->cond);
	unlock(&d->mutex);
}
