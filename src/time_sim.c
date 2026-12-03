#include "codexion.h"

static size_t	get_clock_ms(clockid_t clock)
{
	struct timespec	now;

	if (clock_gettime(clock, &now) != 0)
		return (0);
	return ((size_t)now.tv_sec * 1000 + (size_t)now.tv_nsec / 1000000);
}

size_t	get_time_ms(void)
{
	return (get_clock_ms(CLOCK_MONOTONIC));
}

size_t	get_elapsed_ms(const t_simulation *simulation)
{
	return (get_time_ms() - simulation->start_time);
}

/* Default pthread condition deadlines are on CLOCK_REALTIME. */
void	set_wait_limit(const t_simulation *simulation, size_t deadline,
		struct timespec *limit)
{
	size_t	elapsed;
	size_t	absolute_time;

	elapsed = get_elapsed_ms(simulation);
	absolute_time = get_clock_ms(CLOCK_REALTIME);
	if (deadline > elapsed)
		absolute_time += deadline - elapsed;
	limit->tv_sec = absolute_time / 1000;
	limit->tv_nsec = (absolute_time % 1000) * 1000000;
}

int	simulation_wait_ms(t_simulation *simulation, size_t duration)
{
	struct timespec	limit;
	size_t			deadline;
	int				completed;

	pthread_mutex_lock(&simulation->state_mutex);
	deadline = get_elapsed_ms(simulation) + duration;
	while (!simulation->stopped && get_elapsed_ms(simulation) < deadline)
	{
		set_wait_limit(simulation, deadline, &limit);
		pthread_cond_timedwait(&simulation->state_condition,
			&simulation->state_mutex, &limit);
	}
	completed = !simulation->stopped;
	pthread_mutex_unlock(&simulation->state_mutex);
	return (completed);
}
