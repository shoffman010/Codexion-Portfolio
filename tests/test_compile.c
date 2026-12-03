#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

static t_config	make_config(size_t compiles_required)
{
	t_config	config;

	config.coder_count = 1;
	config.burnout_time = 100;
	config.compile_time = 10;
	config.debug_time = 10;
	config.refactor_time = 10;
	config.compiles_required = compiles_required;
	config.dongle_cooldown = 1;
	config.scheduler = FIFO;
	return (config);
}

static int	test_start_compiling(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	if (!init_simulation(&simulation, make_config(2)))
		return (0);
	coder = &simulation.coders[0];
	simulation_begin(&simulation);
	passed = coder_start_compiling(coder)
		&& get_coder_state(coder) == CODER_COMPILING
		&& coder->last_compile_start <= get_elapsed_ms(&simulation);
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_finish_continues_to_debug(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	if (!init_simulation(&simulation, make_config(2)))
		return (0);
	coder = &simulation.coders[0];
	simulation_begin(&simulation);
	if (!coder_start_compiling(coder))
		return (destroy_simulation(&simulation), 0);
	passed = coder_finish_compiling(coder)
		&& coder->compiles_done == 1
		&& get_coder_state(coder) == CODER_DEBUGGING;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_finish_reaches_compile_target(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	pthread_t		monitor;
	int				passed;

	if (!init_simulation(&simulation, make_config(1)))
		return (0);
	coder = &simulation.coders[0];
	if (pthread_create(&monitor, NULL, monitor_routine, &simulation) != 0)
		return (destroy_simulation(&simulation), 0);
	simulation_begin(&simulation);
	if (!coder_start_compiling(coder))
	{
		simulation_stop(&simulation);
		pthread_join(monitor, NULL);
		return (destroy_simulation(&simulation), 0);
	}
	passed = coder_finish_compiling(coder)
		&& coder->compiles_done == 1
		&& get_coder_state(coder) == CODER_DEBUGGING;
	pthread_join(monitor, NULL);
	passed = passed && simulation_is_stopped(&simulation);
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_stopped_simulation_rejects_compile(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	if (!init_simulation(&simulation, make_config(2)))
		return (0);
	coder = &simulation.coders[0];
	simulation_begin(&simulation);
	simulation_stop(&simulation);
	passed = !coder_start_compiling(coder)
		&& coder->last_compile_start == 0
		&& coder->compiles_done == 0
		&& get_coder_state(coder) == CODER_WAITING;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_expired_deadline_rejects_progress(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	if (!init_simulation(&simulation, make_config(1)))
		return (0);
	coder = &simulation.coders[0];
	simulation_begin(&simulation);
	simulation.start_time -= simulation.config.burnout_time;
	passed = !coder_start_compiling(coder)
		&& coder->last_compile_start == 0;
	set_coder_state(coder, CODER_COMPILING);
	passed = passed && !coder_finish_compiling(coder)
		&& coder->compiles_done == 0
		&& get_coder_state(coder) == CODER_COMPILING;
	destroy_simulation(&simulation);
	return (passed);
}

int	main(void)
{
	if (!test_start_compiling())
		return (printf(TEST_RED "FAIL: start compiling" TEST_RESET "\n"), 1);
	if (!test_finish_continues_to_debug())
		return (printf(TEST_RED "FAIL: finish compiling" TEST_RESET "\n"), 1);
	if (!test_finish_reaches_compile_target())
		return (printf(TEST_RED "FAIL: compile target" TEST_RESET "\n"), 1);
	if (!test_stopped_simulation_rejects_compile())
		return (printf(TEST_RED "FAIL: stopped compile" TEST_RESET "\n"), 1);
	if (!test_expired_deadline_rejects_progress())
		return (printf(TEST_RED "FAIL: expired compile deadline"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: compile state transitions" TEST_RESET "\n");
	return (0);
}
