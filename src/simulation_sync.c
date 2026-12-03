#include "scheduler_internal.h"

int	init_simulation_sync(t_simulation *simulation)
{
	if (pthread_mutex_init(&simulation->state_mutex, NULL) != 0)
		return (0);
	if (pthread_cond_init(&simulation->state_condition, NULL) != 0)
	{
		pthread_mutex_destroy(&simulation->state_mutex);
		return (0);
	}
	if (pthread_mutex_init(&simulation->print_mutex, NULL) != 0)
	{
		pthread_cond_destroy(&simulation->state_condition);
		pthread_mutex_destroy(&simulation->state_mutex);
		return (0);
	}
	if (pthread_mutex_init(&simulation->scheduler_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&simulation->print_mutex);
		pthread_cond_destroy(&simulation->state_condition);
		pthread_mutex_destroy(&simulation->state_mutex);
		return (0);
	}
	if (pthread_cond_init(&simulation->scheduler_condition, NULL) != 0)
	{
		pthread_mutex_destroy(&simulation->scheduler_mutex);
		pthread_mutex_destroy(&simulation->print_mutex);
		pthread_cond_destroy(&simulation->state_condition);
		pthread_mutex_destroy(&simulation->state_mutex);
		return (0);
	}
	return (1);
}

void	destroy_simulation_sync(t_simulation *simulation)
{
	pthread_cond_destroy(&simulation->scheduler_condition);
	pthread_mutex_destroy(&simulation->scheduler_mutex);
	pthread_mutex_destroy(&simulation->print_mutex);
	pthread_cond_destroy(&simulation->state_condition);
	pthread_mutex_destroy(&simulation->state_mutex);
}
