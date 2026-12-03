#include "codexion.h"
#include "test_colors.h"
#include <stdio.h>

static t_request	make_request(t_coder *coder, size_t ticket,
		size_t deadline)
{
	t_request	request;

	request.coder = coder;
	request.ticket = ticket;
	request.deadline = deadline;
	return (request);
}

static int	test_fifo_order(void)
{
	t_request_heap	heap;
	t_coder			coders[2];
	t_request		later;
	t_request		earlier;

	heap.size = 0;
	coders[0].id = 1;
	coders[1].id = 2;
	later = make_request(&coders[0], 8, 10);
	earlier = make_request(&coders[1], 3, 100);
	return (request_heap_push(&heap, &later, FIFO)
		&& request_heap_push(&heap, &earlier, FIFO)
		&& request_heap_peek(&heap) == &earlier
		&& request_heap_remove(&heap, &earlier, FIFO)
		&& request_heap_peek(&heap) == &later);
}

static int	test_edf_order(void)
{
	t_request_heap	heap;
	t_coder			coders[2];
	t_request		later_deadline;
	t_request		earlier_deadline;

	heap.size = 0;
	coders[0].id = 1;
	coders[1].id = 2;
	later_deadline = make_request(&coders[0], 1, 200);
	earlier_deadline = make_request(&coders[1], 9, 100);
	return (request_heap_push(&heap, &later_deadline, EDF)
		&& request_heap_push(&heap, &earlier_deadline, EDF)
		&& request_heap_peek(&heap) == &earlier_deadline);
}

static int	test_edf_tie_breaker(void)
{
	t_request_heap	heap;
	t_coder			coders[2];
	t_request		later;
	t_request		earlier;

	heap.size = 0;
	coders[0].id = 1;
	coders[1].id = 2;
	later = make_request(&coders[0], 7, 100);
	earlier = make_request(&coders[1], 2, 100);
	return (request_heap_push(&heap, &later, EDF)
		&& request_heap_push(&heap, &earlier, EDF)
		&& request_heap_peek(&heap) == &earlier);
}

static int	test_capacity(void)
{
	t_request_heap	heap;
	t_coder			coders[3];
	t_request		requests[3];

	heap.size = 0;
	coders[0].id = 1;
	coders[1].id = 2;
	coders[2].id = 3;
	requests[0] = make_request(&coders[0], 0, 0);
	requests[1] = make_request(&coders[1], 1, 0);
	requests[2] = make_request(&coders[2], 2, 0);
	return (request_heap_push(&heap, &requests[0], FIFO)
		&& request_heap_push(&heap, &requests[1], FIFO)
		&& !request_heap_push(&heap, &requests[2], FIFO));
}

int	main(void)
{
	if (!test_fifo_order())
		return (printf(TEST_RED "FAIL: FIFO heap ordering"
				TEST_RESET "\n"), 1);
	if (!test_edf_order() || !test_edf_tie_breaker())
		return (printf(TEST_RED "FAIL: EDF heap ordering"
				TEST_RESET "\n"), 1);
	if (!test_capacity())
		return (printf(TEST_RED "FAIL: request heap capacity"
				TEST_RESET "\n"), 1);
	printf(TEST_GREEN "PASS: request scheduler heap" TEST_RESET "\n");
	return (0);
}
