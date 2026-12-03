#include "codexion.h"
#include <stdio.h>

static void	print_compile_event(t_coder *coder,
		size_t timestamp, const char *message)
{
	printf("%zu %zu %s\n", timestamp, coder->id, message);
}

int	coder_start_compiling(t_coder *coder)
{
	t_simulation	*simulation;
	size_t			timestamp;

	simulation = coder->simulation;
	pthread_mutex_lock(&simulation->print_mutex);
	pthread_mutex_lock(&simulation->state_mutex);
	timestamp = get_elapsed_ms(simulation);
	if (simulation->stopped || timestamp
		>= coder->last_compile_start + simulation->config.burnout_time)
	{
		pthread_mutex_unlock(&simulation->state_mutex);
		pthread_mutex_unlock(&simulation->print_mutex);
		return (0);
	}
	coder->last_compile_start = timestamp;
	coder->state = CODER_COMPILING;
	pthread_cond_broadcast(&simulation->state_condition);
	pthread_mutex_unlock(&simulation->state_mutex);
	print_compile_event(coder, timestamp, "is compiling");
	pthread_mutex_unlock(&simulation->print_mutex);
	return (1);
}

int	coder_finish_compiling(t_coder *coder)
{
	t_simulation	*simulation;
	size_t			timestamp;

	simulation = coder->simulation;
	pthread_mutex_lock(&simulation->print_mutex);
	pthread_mutex_lock(&simulation->state_mutex);
	if (simulation->stopped || get_elapsed_ms(simulation)
		>= coder->last_compile_start + simulation->config.burnout_time)
	{
		pthread_mutex_unlock(&simulation->state_mutex);
		pthread_mutex_unlock(&simulation->print_mutex);
		return (0);
	}
	coder->compiles_done++;
	coder->state = CODER_DEBUGGING;
	timestamp = get_elapsed_ms(simulation);
	pthread_cond_broadcast(&simulation->state_condition);
	pthread_mutex_unlock(&simulation->state_mutex);
	print_compile_event(coder, timestamp, "is debugging");
	pthread_mutex_unlock(&simulation->print_mutex);
	return (1);
}
