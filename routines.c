#include "codexion.h"

void	*coder_routine(void *arg)
{
	t_coder 	*coder = (t_coder *)arg;
	t_sim		*control = coder->global;
	t_time		time;

	while (1)
	{
		if (simulation_termination(control))
			return (NULL);
		// Lock first dongle
		lock(&coder->first_dongle->mutex);
		log_event("has taken a dongle", coder->cid, control);
		if (control->num_coders == 1)
		{
			while (!simulation_termination(control))
				usleep(250);
			unlock(&coder->first_dongle->mutex);
			return (NULL);
		}
		if (simulation_termination(control))
		{
			unlock(&coder->first_dongle->mutex);
			return (NULL);
		}
		// Lock second dongle
		lock(&coder->second_dongle->mutex);
		log_event("has taken a dongle", coder->cid, control);
		if (simulation_termination(control))
		{
			unlock(&coder->second_dongle->mutex);
			unlock(&coder->first_dongle->mutex);
			return (NULL);
		}
		// Update last compile time
		lock(&coder->state_mutex);
		gettimeofday(&time, NULL);
		coder->last_compile_time = time;
		unlock(&coder->state_mutex);
		log_event("is compiling", coder->cid, control);
		// Compile and update compile count
		if (was_awaken(control->time_to_compile, control))
		{
			unlock(&coder->second_dongle->mutex);
			unlock(&coder->first_dongle->mutex);
			return NULL;
		}
		lock(&coder->state_mutex);
		coder->compile_count += 1;
		unlock(&coder->state_mutex);
		// Unlock dongles and debug and refactor
		unlock(&coder->second_dongle->mutex);
		unlock(&coder->first_dongle->mutex);
		log_event("is debugging", coder->cid, control);
		if (was_awaken(control->time_to_debug, control))
			return NULL;
		log_event("is refactoring", coder->cid, control);
		if (was_awaken(control->time_to_refactor, control))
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
