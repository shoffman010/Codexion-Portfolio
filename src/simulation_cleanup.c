#include "scheduler_internal.h"

void	destroy_simulation(t_simulation *simulation)
{
	size_t	i;

	i = 0;
	while (i < simulation->config.coder_count)
	{
		pthread_mutex_destroy(&simulation->dongles[i].mutex);
		i++;
	}
	free(simulation->dongles);
	free(simulation->coders);
	destroy_simulation_sync(simulation);
}
