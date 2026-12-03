#include "scheduler_internal.h"

void	prepare_request(t_coder *coder)
{
	t_simulation	*simulation;

	simulation = coder->simulation;
	coder->request.ticket = simulation->next_ticket++;
	pthread_mutex_lock(&simulation->state_mutex);
	coder->request.deadline = coder->last_compile_start
		+ simulation->config.burnout_time;
	pthread_mutex_unlock(&simulation->state_mutex);
}

int	queue_request(t_coder *coder, t_dongle *first, t_dongle *second)
{
	t_scheduler	policy;

	policy = coder->simulation->config.scheduler;
	if (!request_heap_push(&first->queue, &coder->request, policy))
		return (0);
	if (request_heap_push(&second->queue, &coder->request, policy))
		return (1);
	request_heap_remove(&first->queue, &coder->request, policy);
	return (0);
}

void	remove_request(t_coder *coder, t_dongle *first, t_dongle *second)
{
	t_scheduler	policy;

	policy = coder->simulation->config.scheduler;
	request_heap_remove(&first->queue, &coder->request, policy);
	request_heap_remove(&second->queue, &coder->request, policy);
}

int	request_can_run(t_coder *coder, t_dongle *first,
		t_dongle *second, size_t now)
{
	return (request_heap_peek(&first->queue) == &coder->request
		&& request_heap_peek(&second->queue) == &coder->request
		&& !first->taken && !second->taken
		&& now >= first->available_at && now >= second->available_at);
}

size_t	cooldown_wake_time(t_coder *coder, t_dongle *first,
		t_dongle *second)
{
	if (request_heap_peek(&first->queue) != &coder->request
		|| request_heap_peek(&second->queue) != &coder->request
		|| first->taken || second->taken)
		return (0);
	if (first->available_at > second->available_at)
		return (first->available_at);
	return (second->available_at);
}
