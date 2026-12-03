#include "codexion.h"

static int	coder_compile(t_coder *coder)
{
	t_simulation	*simulation;

	simulation = coder->simulation;
	if (!wait_for_dongles(coder))
		return (0);
	if (!coder_log_dongles(coder) || !coder_start_compiling(coder))
		return (set_dongles_cd(coder), 0);
	if (!simulation_wait_ms(simulation, simulation->config.compile_time))
		return (set_dongles_cd(coder), 0);
	set_dongles_cd(coder);
	return (coder_finish_compiling(coder));
}

static int	coder_rest(t_coder *coder)
{
	t_simulation	*simulation;

	simulation = coder->simulation;
	if (!simulation_wait_ms(simulation, simulation->config.debug_time)
		|| !coder_finish_debugging(coder))
		return (0);
	if (!simulation_wait_ms(simulation, simulation->config.refactor_time))
		return (0);
	return (coder_finish_refactoring(coder));
}

static void	*coder_routine(void *argument)
{
	t_coder	*coder;

	coder = (t_coder *)argument;
	if (!simulation_wait_for_start(coder->simulation))
		return (NULL);
	if (coder->simulation->config.compiles_required == 0)
		return (set_coder_state(coder, CODER_FINISHED), NULL);
	while (!simulation_is_stopped(coder->simulation))
	{
		if (!coder_compile(coder) || !coder_rest(coder))
			break ;
	}
	return (NULL);
}

static size_t	start_coders(t_simulation *simulation)
{
	size_t	created;

	created = 0;
	while (created < simulation->config.coder_count)
	{
		if (pthread_create(&simulation->coders[created].thread, NULL,
				coder_routine, &simulation->coders[created]) != 0)
		{
			simulation_stop(simulation);
			break ;
		}
		created++;
	}
	return (created);
}

int	run_simulation(t_simulation *simulation)
{
	pthread_t	monitor;
	size_t		created;
	size_t		i;

	if (pthread_create(&monitor, NULL, monitor_routine, simulation) != 0)
		return (simulation_stop(simulation), 0);
	created = start_coders(simulation);
	if (created == simulation->config.coder_count)
		simulation_begin(simulation);
	i = 0;
	while (i < created)
	{
		pthread_join(simulation->coders[i].thread, NULL);
		i++;
	}
	pthread_join(monitor, NULL);
	return (created == simulation->config.coder_count);
}
