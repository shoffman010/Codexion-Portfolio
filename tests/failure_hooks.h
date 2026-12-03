#ifndef FAILURE_HOOKS_H
# define FAILURE_HOOKS_H

# include <stdlib.h>
# include <pthread.h>

void	*test_malloc(size_t size);
void	test_free(void *pointer);
int		test_mutex_init(pthread_mutex_t *mutex,
		const pthread_mutexattr_t *attributes);
int		test_mutex_destroy(pthread_mutex_t *mutex);
int		test_cond_init(pthread_cond_t *condition,
		const pthread_condattr_t *attributes);
int		test_cond_destroy(pthread_cond_t *condition);
int		test_thread_create(pthread_t *thread, const pthread_attr_t *attributes,
		void *(*routine)(void *), void *argument);
int		test_thread_join(pthread_t thread, void **result);

/* Only isolated failure-test objects replace these calls. */
# ifndef TEST_FAILURE_DRIVER
#  define malloc test_malloc
#  define free test_free
#  define pthread_mutex_init test_mutex_init
#  define pthread_mutex_destroy test_mutex_destroy
#  define pthread_cond_init test_cond_init
#  define pthread_cond_destroy test_cond_destroy
#  define pthread_create test_thread_create
#  define pthread_join test_thread_join
# endif

#endif
