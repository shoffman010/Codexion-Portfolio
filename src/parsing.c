#include "helper.h"
#include "codexion.h"

static int	print_error(const char *message);
static int	parse_number(const char *str, int *number);

t_config	parse_config(char **config_arg)
{
	t_config	config;

	config.coder_count = atoi(config_arg[0]);
	config.burnout_time = atoi(config_arg[1]);
	config.compile_time = atoi(config_arg[2]);
	config.debug_time = atoi(config_arg[3]);
	config.refactor_time = atoi(config_arg[4]);
	config.compiles_required = atoi(config_arg[5]);
	config.dongle_cooldown = atoi(config_arg[6]);
	if (strcmp(config_arg[7], "fifo") == 0)
		config.scheduler = FIFO;
	else
		config.scheduler = EDF;
	return (config);
}

int	validate_args(int count, char **args)
{
	int	i;
	int	number;

	i = 1;
	while (i < count - 1)
	{
		if (args[i][0] == '-')
			return (print_error("Negative values are not allowed\n"));
		if (!parse_number(args[i], &number))
			return (print_error("The first 7 arguments must be integers "
					"between 0 and INT_MAX\n"));
		if (i == 1 && number == 0)
			return (print_error("Coder count must be greater than 0\n"));
		i++;
	}
	if (strcmp(args[8], "edf") && strcmp(args[8], "fifo"))
		return (print_error("Scheduler must be either 'edf' or 'fifo'\n"));
	return (1);
}

static int	print_error(const char *message)
{
	write(2, message, ft_strlen(message));
	return (0);
}

static int	parse_number(const char *str, int *number)
{
	int	digit;

	if (!str[0])
		return (0);
	*number = 0;
	while (*str)
	{
		if (*str < '0' || *str > '9')
			return (0);
		digit = *str - '0';
		if (*number > (INT_MAX - digit) / 10)
			return (0);
		*number = (*number * 10) + digit;
		str++;
	}
	return (1);
}
