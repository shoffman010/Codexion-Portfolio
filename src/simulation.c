#include "scheduler_internal.h"

static int	allocate_arrays(t_simulation *simulation)
{
	size_t	count;

	count = simulation->config.coder_count;
	if (count > (size_t)-1 / sizeof(*simulation->coders)
		|| count > (size_t)-1 / sizeof(*simulation->dongles))
		return (0);
	simulation->coders = malloc(count * sizeof(*simulation->coders));
	if (!simulation->coders)
		return (0);
	simulation->dongles = malloc(count * sizeof(*simulation->dongles));
	if (!simulation->dongles)
	{
		free(simulation->coders);
		simulation->coders = NULL;
		return (0);
	}
	return (1);
}

static void	destroy_dongles(t_simulation *simulation, size_t count)
{
	size_t	i;

	i = 0;
	while (i < count)
	{
		pthread_mutex_destroy(&simulation->dongles[i].mutex);
		i++;
	}
}

static int	init_dongles(t_simulation *simulation)
{
	size_t	i;

	i = 0;
	while (i < simulation->config.coder_count)
	{
		simulation->dongles[i].available_at = 0;
		simulation->dongles[i].taken = 0;
		simulation->dongles[i].queue.size = 0;
		simulation->dongles[i].queue.items[0] = NULL;
		simulation->dongles[i].queue.items[1] = NULL;
		if (pthread_mutex_init(&simulation->dongles[i].mutex, NULL) != 0)
			return (destroy_dongles(simulation, i), 0);
		i++;
	}
	return (1);
}

/* Modulo makes the final coder share dongle zero with the first coder. */
static void	init_coders(t_simulation *simulation)
{
	size_t	i;

	i = 0;
	while (i < simulation->config.coder_count)
	{
		simulation->coders[i].id = i + 1;
		simulation->coders[i].last_compile_start = 0;
		simulation->coders[i].compiles_done = 0;
		simulation->coders[i].state = CODER_WAITING;
		simulation->coders[i].request.coder = &simulation->coders[i];
		simulation->coders[i].request.ticket = 0;
		simulation->coders[i].request.deadline = 0;
		simulation->coders[i].left_dongle = &simulation->dongles[i];
		simulation->coders[i].right_dongle = &simulation->dongles[
			(i + 1) % simulation->config.coder_count];
		simulation->coders[i].simulation = simulation;
		i++;
	}
}

int	init_simulation(t_simulation *simulation, t_config config)
{
	simulation->config = config;
	simulation->start_time = 0;
	simulation->started = 0;
	simulation->stopped = 0;
	simulation->next_ticket = 0;
	simulation->coders = NULL;
	simulation->dongles = NULL;
	if (!init_simulation_sync(simulation))
		return (0);
	if (!allocate_arrays(simulation) || !init_dongles(simulation))
	{
		free(simulation->dongles);
		free(simulation->coders);
		destroy_simulation_sync(simulation);
		return (0);
	}
	init_coders(simulation);
	return (1);
}
