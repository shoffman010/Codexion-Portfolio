#ifndef SCHEDULER_INTERNAL_H
# define SCHEDULER_INTERNAL_H

# include "codexion.h"

int			init_simulation_sync(t_simulation *simulation);
void		destroy_simulation_sync(t_simulation *simulation);
void		lock_coder_dongles(t_coder *coder, t_dongle **first,
				t_dongle **second);
void		unlock_coder_dongles(t_dongle *first, t_dongle *second);
void		prepare_request(t_coder *coder);
int			queue_request(t_coder *coder, t_dongle *first,
				t_dongle *second);
void		remove_request(t_coder *coder, t_dongle *first,
				t_dongle *second);
int			request_can_run(t_coder *coder, t_dongle *first,
				t_dongle *second, size_t now);
size_t		cooldown_wake_time(t_coder *coder, t_dongle *first,
				t_dongle *second);

#endif
