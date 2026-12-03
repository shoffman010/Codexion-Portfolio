#include "scheduler_internal.h"

static void	wait_for_scheduler(t_simulation *simulation, size_t wake_time)
{
	struct timespec	limit;

	if (wake_time == 0)
	{
		pthread_cond_wait(&simulation->scheduler_condition,
			&simulation->scheduler_mutex);
		return ;
	}
	set_wait_limit(simulation, wake_time, &limit);
	pthread_cond_timedwait(&simulation->scheduler_condition,
		&simulation->scheduler_mutex, &limit);
}

static int	finish_request(t_coder *coder, t_dongle *first,
		t_dongle *second, int acquired)
{
	remove_request(coder, first, second);
	if (acquired)
	{
		first->taken = 1;
		second->taken = 1;
	}
	else
		pthread_cond_broadcast(&coder->simulation->scheduler_condition);
	unlock_coder_dongles(first, second);
	pthread_mutex_unlock(&coder->simulation->scheduler_mutex);
	return (acquired);
}

int	wait_for_dongles(t_coder *coder)
{
	t_simulation	*simulation;
	t_dongle		*first;
	t_dongle		*second;
	size_t			wake_time;

	if (coder->left_dongle == coder->right_dongle)
		return (0);
	simulation = coder->simulation;
	pthread_mutex_lock(&simulation->scheduler_mutex);
	prepare_request(coder);
	lock_coder_dongles(coder, &first, &second);
	if (!queue_request(coder, first, second))
		return (finish_request(coder, first, second, 0));
	while (!simulation_is_stopped(simulation))
	{
		if (request_can_run(coder, first, second,
				get_elapsed_ms(simulation)))
			return (finish_request(coder, first, second, 1));
		wake_time = cooldown_wake_time(coder, first, second);
		unlock_coder_dongles(first, second);
		wait_for_scheduler(simulation, wake_time);
		lock_coder_dongles(coder, &first, &second);
	}
	return (finish_request(coder, first, second, 0));
}
