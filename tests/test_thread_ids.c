#include "codexion.h"
#include "test_colors.h"
#include "thread_details.h"
#include <stdio.h>

#define TEST_CODER_COUNT 8

typedef struct s_thread_probe
{
	t_coder		*coder;
	pthread_t	observed;
} t_thread_probe;

static t_config	make_config(void)
{
	t_config	config;

	config.coder_count = TEST_CODER_COUNT;
	config.burnout_time = 800;
	config.compile_time = 200;
	config.debug_time = 150;
	config.refactor_time = 100;
	config.compiles_required = 3;
	config.dongle_cooldown = 50;
	config.scheduler = FIFO;
	return (config);
}

static void	*probe_thread(void *argument)
{
	t_thread_probe	*probe;

	probe = (t_thread_probe *)argument;
	probe->observed = pthread_self();
	details_print_thread(probe->coder);
	return (NULL);
}

static size_t	create_threads(t_simulation *simulation,
		t_thread_probe *probes)
{
	size_t	created;

	created = 0;
	while (created < TEST_CODER_COUNT)
	{
		probes[created].coder = &simulation->coders[created];
		if (pthread_create(&simulation->coders[created].thread, NULL,
				probe_thread, &probes[created]) != 0)
			break ;
		created++;
	}
	return (created);
}

static void	join_threads(t_simulation *simulation, size_t count)
{
	size_t	i;

	i = 0;
	while (i < count)
	{
		pthread_join(simulation->coders[i].thread, NULL);
		i++;
	}
}

static int	identifiers_match(t_simulation *simulation,
		t_thread_probe *probes)
{
	size_t	i;

	i = 0;
	while (i < TEST_CODER_COUNT)
	{
		if (simulation->coders[i].id != i + 1
			|| !pthread_equal(simulation->coders[i].thread,
				probes[i].observed))
			return (0);
		i++;
	}
	return (1);
}

int	main(void)
{
	t_simulation	simulation;
	t_thread_probe	probes[TEST_CODER_COUNT];
	size_t			created;
	int				passed;

	if (!init_simulation(&simulation, make_config()))
		return (printf(TEST_RED "FAIL: simulation setup" TEST_RESET "\n"), 1);
	created = create_threads(&simulation, probes);
	join_threads(&simulation, created);
	passed = created == TEST_CODER_COUNT
		&& identifiers_match(&simulation, probes);
	destroy_simulation(&simulation);
	if (!passed)
		return (printf(TEST_RED "FAIL: coder thread identifiers"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: coder thread identifiers" TEST_RESET "\n");
	return (0);
}
