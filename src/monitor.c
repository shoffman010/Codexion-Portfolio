#include "codexion.h"
#include <stdio.h>

static int	all_coders_finished(t_simulation *simulation)
{
	size_t	i;

	i = 0;
	while (i < simulation->config.coder_count)
	{
		if (simulation->coders[i].compiles_done
			< simulation->config.compiles_required)
			return (0);
		i++;
	}
	return (1);
}

static t_coder	*find_burned_out(t_simulation *simulation,
		size_t now, size_t *next_deadline)
{
	t_coder	*coder;
	size_t	deadline;
	size_t	i;

	*next_deadline = (size_t)-1;
	i = 0;
	while (i < simulation->config.coder_count)
	{
		coder = &simulation->coders[i++];
		deadline = coder->last_compile_start
			+ simulation->config.burnout_time;
		if (now >= deadline)
			return (coder);
		if (deadline < *next_deadline)
			*next_deadline = deadline;
	}
	return (NULL);
}

static void	wait_until_deadline(t_simulation *simulation,
		size_t deadline)
{
	struct timespec	limit;

	set_wait_limit(simulation, deadline, &limit);
	pthread_cond_timedwait(&simulation->state_condition,
		&simulation->state_mutex, &limit);
}

static void	wake_scheduler(t_simulation *simulation)
{
	pthread_mutex_lock(&simulation->scheduler_mutex);
	pthread_cond_broadcast(&simulation->scheduler_condition);
	pthread_mutex_unlock(&simulation->scheduler_mutex);
}

void	*monitor_routine(void *argument)
{
	t_simulation	*simulation;
	t_coder			*burned_out;
	size_t			deadline;
	size_t			burnout_time;

	simulation = (t_simulation *)argument;
	if (!simulation_wait_for_start(simulation))
		return (NULL);
	burned_out = NULL;
	burnout_time = 0;
	pthread_mutex_lock(&simulation->state_mutex);
	while (!simulation->stopped)
	{
		if (all_coders_finished(simulation))
			break ;
		burnout_time = get_elapsed_ms(simulation);
		burned_out = find_burned_out(simulation, burnout_time, &deadline);
		if (burned_out)
			break ;
		wait_until_deadline(simulation, deadline);
	}
	if (!simulation->stopped)
	{
		simulation->stopped = 1;
		if (burned_out)
			burned_out->state = CODER_BURNED_OUT;
		pthread_cond_broadcast(&simulation->state_condition);
	}
	pthread_mutex_unlock(&simulation->state_mutex);
	if (burned_out)
	{
		pthread_mutex_lock(&simulation->print_mutex);
		printf("%zu %zu burned out\n", burnout_time, burned_out->id);
		pthread_mutex_unlock(&simulation->print_mutex);
	}
	wake_scheduler(simulation);
	return (NULL);
}
