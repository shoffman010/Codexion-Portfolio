#include "codexion.h"
#include <stdio.h>

int	coder_finish_debugging(t_coder *coder)
{
	t_simulation	*simulation;
	size_t			timestamp;

	simulation = coder->simulation;
	pthread_mutex_lock(&simulation->print_mutex);
	pthread_mutex_lock(&simulation->state_mutex);
	if (simulation->stopped)
	{
		pthread_mutex_unlock(&simulation->state_mutex);
		pthread_mutex_unlock(&simulation->print_mutex);
		return (0);
	}
	timestamp = get_elapsed_ms(simulation);
	coder->state = CODER_REFACTORING;
	pthread_cond_broadcast(&simulation->state_condition);
	pthread_mutex_unlock(&simulation->state_mutex);
	printf("%zu %zu is refactoring\n", timestamp, coder->id);
	pthread_mutex_unlock(&simulation->print_mutex);
	return (1);
}

int	coder_finish_refactoring(t_coder *coder)
{
	t_simulation	*simulation;

	simulation = coder->simulation;
	pthread_mutex_lock(&simulation->state_mutex);
	if (simulation->stopped)
	{
		pthread_mutex_unlock(&simulation->state_mutex);
		return (0);
	}
	coder->state = CODER_WAITING;
	pthread_cond_broadcast(&simulation->state_condition);
	pthread_mutex_unlock(&simulation->state_mutex);
	return (1);
}
