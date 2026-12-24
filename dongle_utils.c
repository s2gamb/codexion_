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

void    push(t_queue *q, int cid)
{
    if (q->first == 0)
        q->first = cid;
    else
        q->second = cid;
}

void    pop(t_queue *q, int cid)
{
    if (q->first == cid)
    {
        q->first = q->second;
        q->second = 0;
    }
    else if (q->second == cid)
        q->second = 0;
}

int is_first(t_queue *q, int cid)
{
    if (q->first == cid)
        return (1);
    return (0);
}

int	acquire_dongle(t_dongle *dongle, t_sim *ctx, t_coder *coder)
{
	struct timespec	abstime;

	lock(&dongle->mutex);
	push(&dongle->queue, coder->cid);
	while (!sim_term(ctx) && (dongle->in_use || now_ms() < dongle->available_at_ms || !is_first(&dongle->queue, coder->cid)))
	{
		if (dongle->in_use || !is_first(&dongle->queue, coder->cid))
			pthread_cond_wait(&dongle->cond, &dongle->mutex);
		else
		{
			abstime = ms_to_timespec(dongle->available_at_ms);
			pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &abstime);
		}
	}
	if (sim_term(ctx))
	{
	    pop(&dongle->queue, coder->cid);
		unlock(&dongle->mutex);
		return (0);
	}
    pop(&dongle->queue, coder->cid);
	dongle->in_use = 1;
	unlock(&dongle->mutex);
	log_event("has taken a dongle", coder->cid, ctx);
	return (1);
}

void	release_dongle(t_dongle *dongle, t_sim *ctx)
{
	lock(&dongle->mutex);
	dongle->in_use = 0;
	dongle->available_at_ms = now_ms() + ctx->dongle_cooldown;
	pthread_cond_broadcast(&dongle->cond);
	unlock(&dongle->mutex);
}
