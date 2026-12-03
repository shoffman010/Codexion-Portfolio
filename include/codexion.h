#ifndef CODEXION_H
# define CODEXION_H

# include "helper.h"
# include <pthread.h>
# include <stdlib.h>
# include <time.h>

typedef enum e_scheduler
{
	FIFO,
	EDF
}	t_scheduler;

typedef enum e_coder_state
{
	CODER_WAITING,
	CODER_COMPILING,
	CODER_DEBUGGING,
	CODER_REFACTORING,
	CODER_FINISHED,
	CODER_BURNED_OUT
}	t_coder_state;

typedef struct s_config
{
	size_t		coder_count;
	size_t		burnout_time;
	size_t		compile_time;
	size_t		debug_time;
	size_t		refactor_time;
	size_t		compiles_required;
	size_t		dongle_cooldown;
	t_scheduler	scheduler;
}	t_config;

t_config	parse_config(char **config_arg);

typedef struct s_dongle	t_dongle;
typedef struct s_coder	t_coder;

# define REQUEST_HEAP_CAPACITY 2

typedef struct s_request
{
	t_coder	*coder;
	size_t	ticket;
	size_t	deadline;
}	t_request;

typedef struct s_request_heap
{
	t_request	*items[REQUEST_HEAP_CAPACITY];
	size_t		size;
}	t_request_heap;

typedef struct s_simulation
{
	t_config		config;
	size_t			start_time;
	int				started;
	int				stopped;
	/* Protects shared stop, timing, and progress state. */
	pthread_mutex_t	state_mutex;
	pthread_cond_t	state_condition;
	/* Serializes state messages written by different threads. */
	pthread_mutex_t	print_mutex;
	/* Coordinates request queues and wakes blocked coders. */
	pthread_mutex_t	scheduler_mutex;
	pthread_cond_t	scheduler_condition;
	size_t			next_ticket;
	t_coder			*coders;
	t_dongle		*dongles;
}	t_simulation;

typedef struct s_coder
{
	pthread_t		thread;
	size_t			id;
	size_t			last_compile_start;
	size_t			compiles_done;
	t_coder_state	state;
	t_request		request;
	t_dongle		*left_dongle;
	t_dongle		*right_dongle;
	/* All coders point to the same shared simulation. */
	t_simulation	*simulation;
}	t_coder;

typedef struct s_dongle
{
	/* Protects taken, available_at, and the request queue. */
	pthread_mutex_t	mutex;
	size_t			available_at;
	int				taken;
	t_request_heap	queue;
}	t_dongle;

int			init_simulation(t_simulation *simulation, t_config config);
void		destroy_simulation(t_simulation *simulation);
size_t		get_time_ms(void);
size_t		get_elapsed_ms(const t_simulation *simulation);
void		set_wait_limit(const t_simulation *simulation, size_t deadline,
				struct timespec *limit);
int			simulation_wait_ms(t_simulation *simulation, size_t duration);
int			run_simulation(t_simulation *simulation);
int			wait_for_dongles(t_coder *coder);
void		set_dongles_cd(t_coder *coder);
int			coder_log_dongles(t_coder *coder);
int			coder_start_compiling(t_coder *coder);
int			coder_finish_compiling(t_coder *coder);
int			coder_finish_debugging(t_coder *coder);
int			coder_finish_refactoring(t_coder *coder);
int			request_precedes(const t_request *first,
				const t_request *second, t_scheduler scheduler);
int			request_heap_push(t_request_heap *heap, t_request *request,
				t_scheduler scheduler);
t_request	*request_heap_peek(t_request_heap *heap);
int			request_heap_remove(t_request_heap *heap, t_request *request,
				t_scheduler scheduler);
int			simulation_is_stopped(t_simulation *simulation);
int			simulation_stop(t_simulation *simulation);
void		simulation_begin(t_simulation *simulation);
int			simulation_wait_for_start(t_simulation *simulation);
void		*monitor_routine(void *argument);
void		set_coder_state(t_coder *coder, t_coder_state state);

t_coder_state	get_coder_state(t_coder *coder);

#endif
