#include "codexion.h"
#include <stdio.h>

int	coder_log_dongles(t_coder *coder)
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
	printf("%zu %zu has taken a dongle\n", timestamp, coder->id);
	printf("%zu %zu has taken a dongle\n", timestamp, coder->id);
	pthread_mutex_unlock(&simulation->state_mutex);
	pthread_mutex_unlock(&simulation->print_mutex);
	return (1);
}
