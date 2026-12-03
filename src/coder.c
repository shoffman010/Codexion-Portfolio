#include "scheduler_internal.h"

void	lock_coder_dongles(t_coder *coder, t_dongle **first,
		t_dongle **second)
{
	*first = coder->left_dongle;
	*second = coder->right_dongle;
	if (*second < *first)
	{
		*first = coder->right_dongle;
		*second = coder->left_dongle;
	}
	pthread_mutex_lock(&(*first)->mutex);
	pthread_mutex_lock(&(*second)->mutex);
}

void	unlock_coder_dongles(t_dongle *first, t_dongle *second)
{
	pthread_mutex_unlock(&second->mutex);
	pthread_mutex_unlock(&first->mutex);
}

void	set_dongles_cd(t_coder *coder)
{
	t_simulation	*simulation;
	t_dongle		*first;
	t_dongle		*second;
	size_t			available_at;

	if (coder->left_dongle == coder->right_dongle)
		return ;
	simulation = coder->simulation;
	pthread_mutex_lock(&simulation->scheduler_mutex);
	lock_coder_dongles(coder, &first, &second);
	available_at = get_elapsed_ms(simulation)
		+ simulation->config.dongle_cooldown;
	first->taken = 0;
	first->available_at = available_at;
	second->taken = 0;
	second->available_at = available_at;
	pthread_cond_broadcast(&simulation->scheduler_condition);
	unlock_coder_dongles(first, second);
	pthread_mutex_unlock(&simulation->scheduler_mutex);
}
