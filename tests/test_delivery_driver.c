#include "codexion.h"
#include <stdio.h>

static void	*run(void *argument)
{
	if (run_simulation(argument))
		return (argument);
	return (NULL);
}

/* Test-only entry point: expose the actual start time, without changing src. */
int	main(int argc, char **argv)
{
	t_simulation	simulation;
	t_config		config;
	pthread_t		runner;
	void			*result;
	int				started;

	if (argc != 2 || (strcmp(argv[1], "fifo") && strcmp(argv[1], "edf")))
		return (1);
	config = (t_config){2, 200, 500, 1, 1, 2, 0, FIFO};
	if (strcmp(argv[1], "edf") == 0)
		config.scheduler = EDF;
	if (!init_simulation(&simulation, config))
		return (1);
	if (pthread_create(&runner, NULL, run, &simulation) != 0)
		return (destroy_simulation(&simulation), 1);
	started = simulation_wait_for_start(&simulation);
	if (started)
	{
		pthread_mutex_lock(&simulation.print_mutex);
		printf("START %zu\n", simulation.start_time);
		pthread_mutex_unlock(&simulation.print_mutex);
	}
	pthread_join(runner, &result);
	destroy_simulation(&simulation);
	return (!started || result != &simulation);
}
