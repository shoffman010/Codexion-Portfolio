#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

typedef struct s_start_probe
{
	t_simulation	*simulation;
	int				started;
}	t_start_probe;

static t_config	make_config(size_t burnout_time)
{
	t_config	config;

	config.coder_count = 2;
	config.burnout_time = burnout_time;
	config.compile_time = 10;
	config.debug_time = 10;
	config.refactor_time = 10;
	config.compiles_required = 1;
	config.dongle_cooldown = 1;
	config.scheduler = FIFO;
	return (config);
}

static void	*wait_for_start(void *argument)
{
	t_start_probe	*probe;

	probe = (t_start_probe *)argument;
	probe->started = simulation_wait_for_start(probe->simulation);
	return (NULL);
}

static int	test_stop_releases_start_waiter(void)
{
	t_simulation	simulation;
	t_start_probe	probe;
	pthread_t		thread;
	int				passed;

	if (!init_simulation(&simulation, make_config(100)))
		return (0);
	probe.simulation = &simulation;
	probe.started = 1;
	if (pthread_create(&thread, NULL, wait_for_start, &probe) != 0)
		return (destroy_simulation(&simulation), 0);
	simulation_stop(&simulation);
	pthread_join(thread, NULL);
	passed = !probe.started;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_monitor_stops_after_completion(void)
{
	t_simulation	simulation;
	pthread_t		monitor;
	int				passed;

	if (!init_simulation(&simulation, make_config(100)))
		return (0);
	simulation.coders[0].compiles_done = 1;
	simulation.coders[1].compiles_done = 1;
	if (pthread_create(&monitor, NULL, monitor_routine, &simulation) != 0)
		return (destroy_simulation(&simulation), 0);
	simulation_begin(&simulation);
	pthread_join(monitor, NULL);
	passed = simulation_is_stopped(&simulation)
		&& get_coder_state(&simulation.coders[0]) != CODER_BURNED_OUT
		&& get_coder_state(&simulation.coders[1]) != CODER_BURNED_OUT;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_monitor_detects_burnout(void)
{
	t_simulation	simulation;
	pthread_t		monitor;
	size_t			elapsed;
	int				passed;

	if (!init_simulation(&simulation, make_config(20)))
		return (0);
	if (pthread_create(&monitor, NULL, monitor_routine, &simulation) != 0)
		return (destroy_simulation(&simulation), 0);
	simulation_begin(&simulation);
	pthread_join(monitor, NULL);
	elapsed = get_elapsed_ms(&simulation);
	passed = simulation_is_stopped(&simulation) && elapsed >= 20
		&& get_coder_state(&simulation.coders[0]) == CODER_BURNED_OUT;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_target_does_not_exempt_burnout(void)
{
	t_simulation	simulation;
	pthread_t		monitor;
	int				passed;

	if (!init_simulation(&simulation, make_config(20)))
		return (0);
	simulation_begin(&simulation);
	simulation.start_time -= 20;
	simulation.coders[0].compiles_done = 1;
	simulation.coders[0].state = CODER_DEBUGGING;
	simulation.coders[1].last_compile_start = 20;
	if (pthread_create(&monitor, NULL, monitor_routine, &simulation) != 0)
		return (destroy_simulation(&simulation), 0);
	pthread_join(monitor, NULL);
	passed = simulation_is_stopped(&simulation)
		&& get_coder_state(&simulation.coders[0]) == CODER_BURNED_OUT
		&& simulation.coders[1].compiles_done == 0;
	destroy_simulation(&simulation);
	return (passed);
}

int	main(void)
{
	if (!test_stop_releases_start_waiter())
		return (printf(TEST_RED "FAIL: stopped start waiter" TEST_RESET "\n"), 1);
	if (!test_monitor_stops_after_completion())
		return (printf(TEST_RED "FAIL: monitor completion" TEST_RESET "\n"), 1);
	if (!test_monitor_detects_burnout())
		return (printf(TEST_RED "FAIL: monitor burnout" TEST_RESET "\n"), 1);
	if (!test_target_does_not_exempt_burnout())
		return (printf(TEST_RED "FAIL: burnout after individual target"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: simulation monitor" TEST_RESET "\n");
	return (0);
}
