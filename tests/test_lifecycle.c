#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

static t_config	make_config(size_t coder_count)
{
	t_config	config;

	config.coder_count = coder_count;
	config.burnout_time = 60000;
	config.compile_time = 200;
	config.debug_time = 150;
	config.refactor_time = 100;
	config.compiles_required = 3;
	config.dongle_cooldown = 50;
	config.scheduler = FIFO;
	return (config);
}

static int	test_ring_layout(void)
{
	t_simulation	simulation;
	int				passed;

	if (!init_simulation(&simulation, make_config(3)))
		return (0);
	passed = simulation.coders[0].id == 1
		&& simulation.coders[0].left_dongle == &simulation.dongles[0]
		&& simulation.coders[0].right_dongle == &simulation.dongles[1]
		&& simulation.coders[2].left_dongle == &simulation.dongles[2]
		&& simulation.coders[2].right_dongle == &simulation.dongles[0];
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_one_coder_layout(void)
{
	t_simulation	simulation;
	int				passed;

	if (!init_simulation(&simulation, make_config(1)))
		return (0);
	passed = simulation.coders[0].left_dongle
		== simulation.coders[0].right_dongle;
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_stop_state(void)
{
	t_simulation	simulation;
	int				passed;

	if (!init_simulation(&simulation, make_config(2)))
		return (0);
	passed = !simulation_is_stopped(&simulation)
		&& simulation_stop(&simulation)
		&& !simulation_stop(&simulation)
		&& simulation_is_stopped(&simulation);
	destroy_simulation(&simulation);
	return (passed);
}

static int	test_thread_lifecycle(void)
{
	t_simulation	simulation;
	int				passed;
	size_t			i;

	if (!init_simulation(&simulation, make_config(8)))
		return (0);
	passed = run_simulation(&simulation) && simulation.start_time != 0
		&& simulation_is_stopped(&simulation);
	i = 0;
	while (passed && i < simulation.config.coder_count)
	{
		passed = simulation.coders[i].compiles_done
			>= simulation.config.compiles_required
			&& !simulation.dongles[i].taken;
		i++;
	}
	destroy_simulation(&simulation);
	return (passed);
}

static void	*run_simulation_thread(void *argument)
{
	t_simulation	*simulation;

	simulation = (t_simulation *)argument;
	if (run_simulation(simulation))
		return (simulation);
	return (NULL);
}

static int	wait_for_compile(t_simulation *simulation)
{
	size_t	deadline;
	size_t	i;

	deadline = get_time_ms() + 1000;
	while (get_time_ms() < deadline)
	{
		i = 0;
		while (i < simulation->config.coder_count)
		{
			if (get_coder_state(&simulation->coders[i]) == CODER_COMPILING)
				return (1);
			i++;
		}
		usleep(100);
	}
	return (0);
}

static int	test_interrupted_compile_releases_dongles(void)
{
	t_simulation	simulation;
	t_config		config;
	pthread_t		runner;
	void			*result;
	int				passed;

	config = make_config(2);
	config.burnout_time = 60000;
	config.compile_time = 60000;
	config.compiles_required = 1;
	config.dongle_cooldown = 0;
	if (!init_simulation(&simulation, config))
		return (0);
	if (pthread_create(&runner, NULL, run_simulation_thread, &simulation) != 0)
		return (destroy_simulation(&simulation), 0);
	passed = wait_for_compile(&simulation);
	simulation_stop(&simulation);
	pthread_join(runner, &result);
	passed = passed && result == &simulation
		&& !simulation.dongles[0].taken && !simulation.dongles[1].taken;
	destroy_simulation(&simulation);
	return (passed);
}

int	main(void)
{
	if (!test_ring_layout())
		return (printf(TEST_RED "FAIL: ring layout" TEST_RESET "\n"), 1);
	if (!test_one_coder_layout())
		return (printf(TEST_RED "FAIL: one-coder layout" TEST_RESET "\n"), 1);
	if (!test_stop_state())
		return (printf(TEST_RED "FAIL: stop state" TEST_RESET "\n"), 1);
	if (!test_thread_lifecycle())
		return (printf(TEST_RED "FAIL: thread lifecycle" TEST_RESET "\n"), 1);
	if (!test_interrupted_compile_releases_dongles())
		return (printf(TEST_RED "FAIL: interrupted compile cleanup"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: simulation lifecycle" TEST_RESET "\n");
	return (0);
}
