#include "codexion.h"

int	simulation_is_stopped(t_simulation *simulation)
{
	int	stopped;

	pthread_mutex_lock(&simulation->state_mutex);
	stopped = simulation->stopped;
	pthread_mutex_unlock(&simulation->state_mutex);
	return (stopped);
}

int	simulation_stop(t_simulation *simulation)
{
	int	changed;

	pthread_mutex_lock(&simulation->state_mutex);
	changed = !simulation->stopped;
	simulation->stopped = 1;
	pthread_cond_broadcast(&simulation->state_condition);
	pthread_mutex_unlock(&simulation->state_mutex);
	if (changed)
	{
		pthread_mutex_lock(&simulation->scheduler_mutex);
		pthread_cond_broadcast(&simulation->scheduler_condition);
		pthread_mutex_unlock(&simulation->scheduler_mutex);
	}
	return (changed);
}

void	simulation_begin(t_simulation *simulation)
{
	size_t	i;

	pthread_mutex_lock(&simulation->state_mutex);
	simulation->start_time = get_time_ms();
	i = 0;
	while (i < simulation->config.coder_count)
	{
		simulation->coders[i].last_compile_start = 0;
		i++;
	}
	simulation->started = 1;
	pthread_cond_broadcast(&simulation->state_condition);
	pthread_mutex_unlock(&simulation->state_mutex);
}

int	simulation_wait_for_start(t_simulation *simulation)
{
	int	can_start;

	pthread_mutex_lock(&simulation->state_mutex);
	while (!simulation->started && !simulation->stopped)
		pthread_cond_wait(&simulation->state_condition,
			&simulation->state_mutex);
	can_start = simulation->started && !simulation->stopped;
	pthread_mutex_unlock(&simulation->state_mutex);
	return (can_start);
}

void	set_coder_state(t_coder *coder, t_coder_state state)
{
	pthread_mutex_lock(&coder->simulation->state_mutex);
	coder->state = state;
	pthread_cond_broadcast(&coder->simulation->state_condition);
	pthread_mutex_unlock(&coder->simulation->state_mutex);
}

t_coder_state	get_coder_state(t_coder *coder)
{
	t_coder_state	state;

	pthread_mutex_lock(&coder->simulation->state_mutex);
	state = coder->state;
	pthread_mutex_unlock(&coder->simulation->state_mutex);
	return (state);
}
