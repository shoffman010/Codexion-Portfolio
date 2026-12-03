#define TEST_FAILURE_DRIVER
#include "failure_hooks.h"
#include "codexion.h"
#include "test_colors.h"
#include <errno.h>
#include <stdio.h>

/* Hooks run in the lifecycle-owning thread, not in coder/monitor workers. */
enum e_failure_kind {ALLOCATE, MUTEX, CONDITION, THREAD, FAILURE_KINDS};
static int	g_kind;
static int	g_fail_at;
static int	g_calls[FAILURE_KINDS];
static int	g_live[FAILURE_KINDS];
static int	g_cleanup_error;

static int	should_fail(int kind)
{
	g_calls[kind]++;
	return (kind == g_kind && g_calls[kind] == g_fail_at);
}

void	*test_malloc(size_t size)
{
	void	*pointer;

	if (should_fail(ALLOCATE))
		return (NULL);
	pointer = malloc(size);
	if (pointer)
		g_live[ALLOCATE]++;
	return (pointer);
}

void	test_free(void *pointer)
{
	if (pointer)
		g_live[ALLOCATE]--;
	free(pointer);
}

int	test_mutex_init(pthread_mutex_t *mutex,
		const pthread_mutexattr_t *attributes)
{
	int	result;

	if (should_fail(MUTEX))
		return (EAGAIN);
	result = pthread_mutex_init(mutex, attributes);
	if (result == 0)
		g_live[MUTEX]++;
	return (result);
}

int	test_mutex_destroy(pthread_mutex_t *mutex)
{
	int	result;

	result = pthread_mutex_destroy(mutex);
	if (result == 0)
		g_live[MUTEX]--;
	else
		g_cleanup_error = 1;
	return (result);
}

int	test_cond_init(pthread_cond_t *condition,
		const pthread_condattr_t *attributes)
{
	int	result;

	if (should_fail(CONDITION))
		return (EAGAIN);
	result = pthread_cond_init(condition, attributes);
	if (result == 0)
		g_live[CONDITION]++;
	return (result);
}

int	test_cond_destroy(pthread_cond_t *condition)
{
	int	result;

	result = pthread_cond_destroy(condition);
	if (result == 0)
		g_live[CONDITION]--;
	else
		g_cleanup_error = 1;
	return (result);
}

int	test_thread_create(pthread_t *thread, const pthread_attr_t *attributes,
		void *(*routine)(void *), void *argument)
{
	int	result;

	if (should_fail(THREAD))
		return (EAGAIN);
	result = pthread_create(thread, attributes, routine, argument);
	if (result == 0)
		g_live[THREAD]++;
	return (result);
}

int	test_thread_join(pthread_t thread, void **result)
{
	int	status;

	status = pthread_join(thread, result);
	if (status == 0)
		g_live[THREAD]--;
	else
		g_cleanup_error = 1;
	return (status);
}

static int	run_case(int kind, int fail_at)
{
	t_simulation	simulation;
	t_config		config;
	int				initialized;
	int				passed;
	int				i;

	memset(g_calls, 0, sizeof(g_calls));
	memset(g_live, 0, sizeof(g_live));
	g_cleanup_error = 0;
	g_kind = kind;
	g_fail_at = fail_at;
	config = (t_config){3, 60000, 1, 1, 1, 0, 0, EDF};
	initialized = init_simulation(&simulation, config);
	passed = !initialized;
	if (initialized)
	{
		passed = run_simulation(&simulation) == (fail_at == 0);
		passed = passed && simulation_is_stopped(&simulation)
			&& (simulation.started == (fail_at == 0));
		destroy_simulation(&simulation);
	}
	passed = passed && initialized == (kind == THREAD || fail_at == 0)
		&& (fail_at == 0 || g_calls[kind] == fail_at) && !g_cleanup_error;
	i = 0;
	while (i < FAILURE_KINDS)
		passed = (g_live[i++] == 0) && passed;
	if (!passed)
		printf(TEST_RED "FAIL: cleanup kind=%d call=%d" TEST_RESET "\n",
			kind, fail_at);
	return (passed);
}

int	main(void)
{
	int	kind;
	int	call;
	int	limits[FAILURE_KINDS];

	limits[ALLOCATE] = 2;
	limits[MUTEX] = 6;
	limits[CONDITION] = 2;
	limits[THREAD] = 4;
	if (!run_case(THREAD, 0))
		return (1);
	kind = 0;
	while (kind < FAILURE_KINDS)
	{
		call = 1;
		while (call <= limits[kind])
			if (!run_case(kind, call++))
				return (1);
		kind++;
	}
	printf(TEST_GREEN "PASS: allocation, sync, and thread failure cleanup"
		TEST_RESET "\n");
	return (0);
}
