#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

typedef struct s_wait_probe
{
	t_coder	*coder;
	int		acquired;
	void	*order;
}	t_wait_probe;

typedef struct s_order
{
	pthread_mutex_t	mutex;
	size_t			count;
	size_t			ids[2];
}	t_order;

static t_config	make_config(size_t count, size_t cooldown)
{
	t_config	config;

	config.coder_count = count;
	config.burnout_time = 800;
	config.compile_time = 200;
	config.debug_time = 150;
	config.refactor_time = 100;
	config.compiles_required = 3;
	config.dongle_cooldown = cooldown;
	config.scheduler = FIFO;
	return (config);
}

static int	test_acquire_and_release(void)
{
	t_simulation	simulation;
	int				passed;

	if (!init_simulation(&simulation, make_config(2, 0)))
		return (0);
	simulation.start_time = get_time_ms();
	passed = wait_for_dongles(&simulation.coders[0]);
	passed = passed && coder_log_dongles(&simulation.coders[0]);
	passed = passed && simulation.dongles[0].taken
		&& simulation.dongles[1].taken;
	set_dongles_cd(&simulation.coders[0]);
	passed = passed && !simulation.dongles[0].taken
		&& !simulation.dongles[1].taken;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_stopped_log_is_rejected(void)
{
	t_simulation	simulation;
	int				passed;

	if (!init_simulation(&simulation, make_config(2, 0)))
		return (0);
	simulation.start_time = get_time_ms();
	passed = wait_for_dongles(&simulation.coders[0]);
	simulation_stop(&simulation);
	passed = passed && !coder_log_dongles(&simulation.coders[0]);
	set_dongles_cd(&simulation.coders[0]);
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_cooldown_wait(void)
{
	t_simulation	simulation;
	size_t			released_at;
	size_t			acquired_at;
	int				passed;

	if (!init_simulation(&simulation, make_config(2, 30)))
		return (0);
	simulation.start_time = get_time_ms();
	passed = wait_for_dongles(&simulation.coders[0]);
	set_dongles_cd(&simulation.coders[0]);
	released_at = get_elapsed_ms(&simulation);
	passed = passed && wait_for_dongles(&simulation.coders[1]);
	acquired_at = get_elapsed_ms(&simulation);
	passed = passed && acquired_at >= released_at + 29;
	set_dongles_cd(&simulation.coders[1]);
	destroy_simulation(&simulation);
	return (passed);
}

static void	*wait_for_pair(void *argument)
{
	t_wait_probe	*probe;
	t_order			*order;

	probe = (t_wait_probe *)argument;
	probe->acquired = wait_for_dongles(probe->coder);
	order = (t_order *)probe->order;
	if (probe->acquired && order)
	{
		pthread_mutex_lock(&order->mutex);
		order->ids[order->count++] = probe->coder->id;
		pthread_mutex_unlock(&order->mutex);
		set_dongles_cd(probe->coder);
	}
	return (NULL);
}

static int	request_is_queued(t_coder *coder)
{
	t_request_heap	*heap;
	size_t			index;
	int				found;

	pthread_mutex_lock(&coder->simulation->scheduler_mutex);
	heap = &coder->left_dongle->queue;
	index = 0;
	found = 0;
	while (index < heap->size)
	{
		if (heap->items[index] == &coder->request)
			found = 1;
		index++;
	}
	pthread_mutex_unlock(&coder->simulation->scheduler_mutex);
	return (found);
}

static int	wait_until_queued(t_coder *coder)
{
	size_t	limit;

	limit = get_time_ms() + 1000;
	while (get_time_ms() < limit)
	{
		if (request_is_queued(coder))
			return (1);
		usleep(100);
	}
	return (0);
}

static int	test_pair_order(t_scheduler policy, size_t first_start,
		size_t expected_first)
{
	t_simulation	simulation;
	t_wait_probe	probes[2];
	pthread_t		threads[2];
	t_order			order;
	size_t			created;
	size_t			index;
	int				passed;

	if (!init_simulation(&simulation, make_config(3, 0)))
		return (0);
	simulation.config.scheduler = policy;
	simulation.coders[2].last_compile_start = first_start;
	simulation.start_time = get_time_ms();
	passed = wait_for_dongles(&simulation.coders[0]);
	pthread_mutex_init(&order.mutex, NULL);
	order.count = 0;
	probes[0] = (t_wait_probe){&simulation.coders[2], -1, &order};
	probes[1] = (t_wait_probe){&simulation.coders[1], -1, &order};
	created = 0;
	if (passed && pthread_create(&threads[0], NULL,
			wait_for_pair, &probes[0]) == 0)
		created++;
	else
		passed = 0;
	passed = passed && wait_until_queued(probes[0].coder);
	if (passed && pthread_create(&threads[1], NULL,
			wait_for_pair, &probes[1]) == 0)
		created++;
	else
		passed = 0;
	passed = passed && wait_until_queued(probes[1].coder);
	if (!passed)
		simulation_stop(&simulation);
	set_dongles_cd(&simulation.coders[0]);
	index = 0;
	while (index < created)
		pthread_join(threads[index++], NULL);
	passed = passed && order.count == 2
		&& order.ids[0] == expected_first
		&& order.ids[1] == 5 - expected_first;
	pthread_mutex_destroy(&order.mutex);
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_stop_wakes_waiter(void)
{
	t_simulation	simulation;
	t_wait_probe	probe;
	pthread_t		thread;
	int				passed;

	if (!init_simulation(&simulation, make_config(2, 0)))
		return (0);
	simulation.start_time = get_time_ms();
	passed = wait_for_dongles(&simulation.coders[0]);
	probe.coder = &simulation.coders[1];
	probe.acquired = -1;
	probe.order = NULL;
	if (pthread_create(&thread, NULL, wait_for_pair, &probe) != 0)
		return (set_dongles_cd(&simulation.coders[0]),
			destroy_simulation(&simulation), 0);
	usleep(5000);
	simulation_stop(&simulation);
	pthread_join(thread, NULL);
	passed = passed && probe.acquired == 0
		&& simulation.dongles[0].queue.size == 0
		&& simulation.dongles[1].queue.size == 0;
	set_dongles_cd(&simulation.coders[0]);
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_one_coder(void)
{
	t_simulation	simulation;
	int				passed;

	if (!init_simulation(&simulation, make_config(1, 0)))
		return (0);
	simulation.start_time = get_time_ms();
	passed = !wait_for_dongles(&simulation.coders[0])
		&& !simulation.dongles[0].taken;
	destroy_simulation(&simulation);
	return (passed);
}

int	main(void)
{
	if (!test_acquire_and_release())
		return (printf(TEST_RED "FAIL: dongle acquisition and release"
				TEST_RESET "\n"), 1);
	if (!test_cooldown_wait())
		return (printf(TEST_RED "FAIL: cooldown wait" TEST_RESET "\n"), 1);
	if (!test_pair_order(FIFO, 100, 3))
		return (printf(TEST_RED "FAIL: FIFO pair ordering"
				TEST_RESET "\n"), 1);
	if (!test_pair_order(EDF, 100, 2) || !test_pair_order(EDF, 0, 3))
		return (printf(TEST_RED "FAIL: EDF pair ordering or arrival tie-break"
				TEST_RESET "\n"), 1);
	if (!test_stop_wakes_waiter())
		return (printf(TEST_RED "FAIL: stop wakes waiter"
				TEST_RESET "\n"), 1);
	if (!test_one_coder())
		return (printf(TEST_RED "FAIL: one-coder acquisition"
				TEST_RESET "\n"), 1);
	if (!test_stopped_log_is_rejected())
		return (printf(TEST_RED "FAIL: stopped dongle log"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: queued dongle acquisition" TEST_RESET "\n");
	return (0);
}
