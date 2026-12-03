#include "helper.h"
#include "codexion.h"

static int	print_main_error(const char *message, int status);

int	main(int argc, char **argv)
{
	t_config		config;
	t_simulation	simulation;

	if (argc != 9)
		return (print_main_error(
				"The command line arguments count need to be exactly 8\n"
				"Usage:\n"
				"./codexion number_of_coders time_to_burnout "
				"time_to_compile time_to_debug "
				"time_to_refactor number_of_compiles_required "
				"dongle_cooldown scheduler\n", 1));
	if (!validate_args(argc, argv))
		return (2);
	config = parse_config(argv + 1);
	if (!init_simulation(&simulation, config))
		return (print_main_error("Failed to initialize simulation\n", 3));
	if (!run_simulation(&simulation))
	{
		destroy_simulation(&simulation);
		return (print_main_error("Failed to run simulation\n", 4));
	}
	destroy_simulation(&simulation);
	return (0);
}

static int	print_main_error(const char *message, int status)
{
	write(2, message, ft_strlen(message));
	return (status);
}
