#include "codexion.h"

int	main(int argc, char **argv)
{
	int				tnum;
	int				started;
	int				ret = 0;
	t_coder				*coders;
	pthread_mutex_t			*dongles;
	t_sim				data;
	pthread_t			monitoring_thread_id;

	if (parse_args(argc, argv, &data) != 0)
	{
		fprintf(stderr, "Bad input\n");
		return (1);
	}
	tnum = data.num_coders;
	if (tnum < 1)
		return (1);
	if (simulation_initialisation(tnum, &coders, &dongles, &data) != 0)
		return (1);
	started = run_coder_threads(coders, tnum);
	if (started != tnum || pthread_create(&monitoring_thread_id, NULL,
			&monitoring_routine, &data) != 0)
	{
		set_stop(&data);
		ret = 1;
	}
	else if (pthread_join(monitoring_thread_id, NULL) != 0)
	{
		set_stop(&data);
		ret = 1;
	}
	if (join_coders_threads(coders, started) != 0)
		ret = 1;
	cleanup(tnum, dongles, &data, coders);
	return (ret);
}
