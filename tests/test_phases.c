#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

typedef struct s_wait_probe
{
	t_simulation	*simulation;
	size_t			duration;
	int				completed;
}	t_wait_probe;

static t_config	make_config(void)
{
	t_config	config;

	config.coder_count = 1;
	config.burnout_time = 1000;
	config.compile_time = 10;
	config.debug_time = 10;
	config.refactor_time = 10;
	config.compiles_required = 2;
	config.dongle_cooldown = 1;
	config.scheduler = FIFO;
	return (config);
}

static void	*wait_for_phase(void *argument)
{
	t_wait_probe	*probe;

	probe = (t_wait_probe *)argument;
	probe->completed = simulation_wait_ms(probe->simulation, probe->duration);
	return (NULL);
}

static int	test_debug_and_refactor_transitions(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	if (!init_simulation(&simulation, make_config()))
		return (0);
	coder = &simulation.coders[0];
	simulation_begin(&simulation);
	set_coder_state(coder, CODER_DEBUGGING);
	passed = simulation_wait_ms(&simulation, 0)
		&& coder_finish_debugging(coder)
		&& get_coder_state(coder) == CODER_REFACTORING
		&& simulation_wait_ms(&simulation, 0)
		&& coder_finish_refactoring(coder)
		&& get_coder_state(coder) == CODER_WAITING;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_timed_wait_completes(void)
{
	t_simulation	simulation;
	size_t			started_at;
	int				passed;

	if (!init_simulation(&simulation, make_config()))
		return (0);
	simulation_begin(&simulation);
	started_at = get_elapsed_ms(&simulation);
	passed = simulation_wait_ms(&simulation, 10)
		&& get_elapsed_ms(&simulation) >= started_at + 10;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_stop_interrupts_wait(void)
{
	t_simulation	simulation;
	t_wait_probe	probe;
	pthread_t		thread;
	int				passed;

	if (!init_simulation(&simulation, make_config()))
		return (0);
	simulation_begin(&simulation);
	probe.simulation = &simulation;
	probe.duration = 60000;
	probe.completed = 1;
	if (pthread_create(&thread, NULL, wait_for_phase, &probe) != 0)
		return (destroy_simulation(&simulation), 0);
	usleep(10000);
	simulation_stop(&simulation);
	pthread_join(thread, NULL);
	passed = !probe.completed;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_stopped_transition_is_rejected(void)
{
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	if (!init_simulation(&simulation, make_config()))
		return (0);
	coder = &simulation.coders[0];
	simulation_begin(&simulation);
	set_coder_state(coder, CODER_DEBUGGING);
	simulation_stop(&simulation);
	passed = !coder_finish_debugging(coder)
		&& !coder_finish_refactoring(coder)
		&& get_coder_state(coder) == CODER_DEBUGGING;
	destroy_simulation(&simulation);
	return (passed);
}

int	main(void)
{
	if (!test_debug_and_refactor_transitions())
		return (printf(TEST_RED "FAIL: phase transitions" TEST_RESET "\n"), 1);
	if (!test_timed_wait_completes())
		return (printf(TEST_RED "FAIL: timed phase wait" TEST_RESET "\n"), 1);
	if (!test_stop_interrupts_wait())
		return (printf(TEST_RED "FAIL: interrupted wait" TEST_RESET "\n"), 1);
	if (!test_stopped_transition_is_rejected())
		return (printf(TEST_RED "FAIL: stopped transition" TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: debug and refactor phases" TEST_RESET "\n");
	return (0);
}
