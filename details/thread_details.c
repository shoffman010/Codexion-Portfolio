#include "thread_details.h"
#include <stdio.h>

#define DETAILS_RED "\033[31m"
#define DETAILS_RESET "\033[0m"

static const char	*coder_state_name(t_coder_state state)
{
	if (state == CODER_WAITING)
		return ("waiting");
	if (state == CODER_COMPILING)
		return ("compiling");
	if (state == CODER_DEBUGGING)
		return ("debugging");
	if (state == CODER_REFACTORING)
		return ("refactoring");
	if (state == CODER_FINISHED)
		return ("finished");
	if (state == CODER_BURNED_OUT)
		return ("burned out");
	return ("unknown");
}

static void	print_thread_token(pthread_t thread)
{
	unsigned char	*bytes;
	size_t			i;

	bytes = (unsigned char *)&thread;
	i = sizeof(thread);
	while (i > 0)
		printf("%02x", bytes[--i]);
}

void	details_print_thread(t_coder *coder)
{
	pthread_t		current;
	t_coder_state	state;

	current = pthread_self();
	state = get_coder_state(coder);
	pthread_mutex_lock(&coder->simulation->print_mutex);
	printf(DETAILS_RED "[details] coder %zu | pthread ID: ", coder->id);
	print_thread_token(current);
	printf(" | state: %s" DETAILS_RESET "\n", coder_state_name(state));
	pthread_mutex_unlock(&coder->simulation->print_mutex);
}
