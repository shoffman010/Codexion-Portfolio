#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

int	main(void)
{
	t_config		config;
	t_simulation	simulation;
	pthread_t		monitor;
	int				passed;

	config = (t_config){2, 60000, 1, 1, 1, 2, 0, EDF};
	if (!init_simulation(&simulation, config))
		return (1);
	simulation.coders[0].compiles_done = 3;
	simulation.coders[1].compiles_done = 1;
	if (pthread_create(&monitor, NULL, monitor_routine, &simulation) != 0)
		return (destroy_simulation(&simulation), 1);
	simulation_begin(&simulation);
	passed = simulation_wait_ms(&simulation, 20);
	pthread_mutex_lock(&simulation.state_mutex);
	simulation.coders[1].compiles_done = 2;
	pthread_cond_broadcast(&simulation.state_condition);
	pthread_mutex_unlock(&simulation.state_mutex);
	passed = !simulation_wait_ms(&simulation, 1000) && passed;
	simulation_stop(&simulation);
	pthread_join(monitor, NULL);
	destroy_simulation(&simulation);
	if (!passed)
		return (printf(TEST_RED "FAIL: completion requires every coder"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: global completion threshold" TEST_RESET "\n");
	return (0);
}
