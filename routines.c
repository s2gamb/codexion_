#include "codexion.h"

void	*sleep_release_null(t_coder *c, t_sim *ctx)
{
	while (!sim_term(ctx))
		usleep(250);
	release_dongle(c->first_dongle, ctx);
	return (NULL);
}

void	*release_null(t_coder *c, t_sim *ctx)
{
	release_dongle(c->first_dongle, ctx);
	return (NULL);
}

void	*release_both_null(t_coder *c, t_sim *ctx)
{
	release_dongle(c->second_dongle, ctx);
	release_dongle(c->first_dongle, ctx);
	return (NULL);
}

void	*coder_routine(void *arg)
{
	t_coder 	*coder = (t_coder *)arg;
	t_sim		*ctx = coder->global;
	t_time		time;

	while (1)
	{
		if (sim_term(ctx))
			return (NULL);
		if (!acquire_dongle(coder->first_dongle, ctx, coder))
			return (NULL);
		if (ctx->num_coders == 1)
			return (sleep_release_null(coder, ctx));
		if (sim_term(ctx))
			return (release_null(coder, ctx));
		if (!acquire_dongle(coder->second_dongle, ctx, coder))
			return (release_null(coder, ctx));
		if (sim_term(ctx))
			return (release_both_null(coder, ctx));
		lock(&coder->state_mutex);
		gettimeofday(&time, NULL);
		coder->last_compile_time = time;
		unlock(&coder->state_mutex);
		log_event("is compiling", coder->cid, ctx);
		// Compile and update compile count
		if (was_awaken(ctx->time_to_compile, ctx))
			return (release_both_null(coder, ctx));
		lock(&coder->state_mutex);
		coder->compile_count += 1;
		unlock(&coder->state_mutex);
		release_dongle(coder->second_dongle, ctx);
		release_dongle(coder->first_dongle, ctx);
		log_event("is debugging", coder->cid, ctx);
		if (was_awaken(ctx->time_to_debug, ctx))
			return NULL;
		log_event("is refactoring", coder->cid, ctx);
		if (was_awaken(ctx->time_to_refactor, ctx))
			return NULL;
	}
}

void	*monitoring_routine(void *arg)
{
	t_sim	*ctx = (t_sim *)arg;
	t_time	lctime;
	t_time	time;
	t_coder	*coder;
	int	number_of_compiles;
	int	number_of_all_compiles;
	int	tnum;
	long	timestamp;

	tnum = ctx->num_coders;
	while (1)
	{
	        if (sim_term(ctx))
			return (NULL);
		number_of_all_compiles = 0;
		for (int i = 0; i < tnum; i++)
		{
			coder = &ctx->coders[i];
			lock(&coder->state_mutex);
			lctime = coder->last_compile_time;
			number_of_compiles = coder->compile_count;
			unlock(&coder->state_mutex);
			gettimeofday(&time, NULL);
			timestamp = time_sub(time, lctime);
			if (timestamp >= ctx->time_to_burnout)
			{
				log_burnout(ctx, coder->cid);
				return (NULL);
			}
			if (number_of_compiles >= ctx->number_of_compiles_required)
				number_of_all_compiles++;
		}
		if (number_of_all_compiles == tnum)
		{
			set_stop(ctx);
			return (NULL);
		}
		usleep(420);
	}
}
