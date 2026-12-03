#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

/* Reaching an individual target must not prevent another complete cycle. */
int	main(void)
{
	t_config		config;
	t_simulation	simulation;
	t_coder			*coder;
	int				passed;

	config = (t_config){2, 60000, 0, 1, 1, 1, 0, EDF};
	if (!init_simulation(&simulation, config))
		return (1);
	simulation_begin(&simulation);
	coder = &simulation.coders[0];
	passed = coder_start_compiling(coder);
	passed = coder_finish_compiling(coder) && passed;
	passed = passed && coder->compiles_done == 1
		&& coder->state == CODER_DEBUGGING
		&& simulation.coders[1].compiles_done == 0
		&& !simulation_is_stopped(&simulation);
	passed = passed && coder_finish_debugging(coder)
		&& coder_finish_refactoring(coder) && coder_start_compiling(coder)
		&& coder_finish_compiling(coder) && coder->compiles_done == 2
		&& coder->state == CODER_DEBUGGING;
	destroy_simulation(&simulation);
	if (!passed)
		return (printf(TEST_RED "FAIL: coder retires before global completion"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: coder continues after its own target"
		TEST_RESET "\n");
	return (0);
}
