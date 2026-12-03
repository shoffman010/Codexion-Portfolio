#include "scheduler_internal.h"
#include "test_colors.h"
#include <stdio.h>

/* Test-only clock: each read advances one millisecond. */
static size_t	g_now;
static size_t	g_clock_reads;

size_t	get_elapsed_ms(const t_simulation *simulation)
{
	(void)simulation;
	g_clock_reads++;
	return (g_now++);
}

static int	test_start_at(size_t now, int expected)
{
	t_simulation	simulation;
	t_coder			coder;
	int				passed;

	memset(&simulation, 0, sizeof(simulation));
	memset(&coder, 0, sizeof(coder));
	simulation.config.burnout_time = 10;
	coder.simulation = &simulation;
	coder.id = 1;
	coder.last_compile_start = 40;
	coder.state = CODER_WAITING;
	g_now = now;
	g_clock_reads = 0;
	if (!init_simulation_sync(&simulation))
		return (0);
	passed = coder_start_compiling(&coder) == expected;
	passed = passed && g_clock_reads == 1 && coder.compiles_done == 0;
	if (expected)
		passed = passed && coder.last_compile_start == now
			&& coder.state == CODER_COMPILING;
	else
		passed = passed && coder.last_compile_start == 40
			&& coder.state == CODER_WAITING;
	destroy_simulation_sync(&simulation);
	return (passed);
}

int	main(void)
{
	if (!test_start_at(49, 1))
		return (printf(TEST_RED "FAIL: compile start must use the checked time"
				TEST_RESET "\n"), 1);
	if (!test_start_at(50, 0) || !test_start_at(51, 0))
		return (printf(TEST_RED "FAIL: compile at or after deadline"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: compile clock boundaries" TEST_RESET "\n");
	return (0);
}
