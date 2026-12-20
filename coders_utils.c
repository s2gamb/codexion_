#include "codexion.h"

int	init_coders(t_coder *coders, int tnum, pthread_mutex_t *dongles, t_sim *data)
{
	int	i = 0;

	while (i < tnum)
	{
		coders[i].cid = 1 + i;
		if (i != 0)
		{
			coders[i].first_dongle = &dongles[i];
			coders[i].second_dongle = &dongles[(i + 1) % tnum];
		}
		else
		{
			coders[i].second_dongle = &dongles[i];
			coders[i].first_dongle = &dongles[(i + 1) % tnum];
		}
		coders[i].global = data;
		if (pthread_mutex_init(&coders[i].state_mutex, NULL) != 0)
			return (i);
		coders[i].last_compile_time = data->start_time;
		coders[i].compile_count = 0;
		i++;
	}
	return (i);
}

int	run_coder_threads(t_coder *coders, int tnum)
{
	int i = 0;

	while (i < tnum)
	{
		if (pthread_create(
			&coders[i].thread_id,	// то куда положить pthread_t
			NULL,			// NULL for default arg parameters
			&coder_routine,		// function to call
			&coders[i]		// arguments
		) != 0)
			return (i);
		i++;
	}
	return (i);
}

int	join_coders_threads(t_coder *coders, int tnum)
{
	int	ret = 0;

	while (tnum--)
	{
		if (pthread_join(coders[tnum].thread_id, NULL) != 0)
			ret = 1;
	}
	return (ret);
}
