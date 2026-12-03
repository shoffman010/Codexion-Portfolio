#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

static int	test_fifo_config(void)
{
	char		*arguments[8];
	t_config	config;

	arguments[0] = "5";
	arguments[1] = "800";
	arguments[2] = "200";
	arguments[3] = "150";
	arguments[4] = "100";
	arguments[5] = "3";
	arguments[6] = "50";
	arguments[7] = "fifo";
	config = parse_config(arguments);
	return (config.coder_count == 5
		&& config.burnout_time == 800
		&& config.compile_time == 200
		&& config.debug_time == 150
		&& config.refactor_time == 100
		&& config.compiles_required == 3
		&& config.dongle_cooldown == 50
		&& config.scheduler == FIFO);
}

static int	test_edf_config(void)
{
	char		*arguments[8];
	t_config	config;

	arguments[0] = "1";
	arguments[1] = "0";
	arguments[2] = "0";
	arguments[3] = "0";
	arguments[4] = "0";
	arguments[5] = "0";
	arguments[6] = "0";
	arguments[7] = "edf";
	config = parse_config(arguments);
	return (config.coder_count == 1
		&& config.burnout_time == 0
		&& config.compile_time == 0
		&& config.debug_time == 0
		&& config.refactor_time == 0
		&& config.compiles_required == 0
		&& config.dongle_cooldown == 0
		&& config.scheduler == EDF);
}

int	main(void)
{
	if (!test_fifo_config())
		return (printf(TEST_RED "FAIL: FIFO configuration parsing"
				TEST_RESET "\n"), 1);
	if (!test_edf_config())
		return (printf(TEST_RED "FAIL: EDF configuration parsing"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: configuration parsing" TEST_RESET "\n");
	return (0);
}
