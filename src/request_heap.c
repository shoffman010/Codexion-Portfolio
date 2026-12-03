#include "codexion.h"

static void	swap_requests(t_request **first, t_request **second)
{
	t_request	*temporary;

	temporary = *first;
	*first = *second;
	*second = temporary;
}

int	request_heap_push(t_request_heap *heap, t_request *request,
		t_scheduler scheduler)
{
	size_t	index;
	size_t	parent;

	if (heap->size == REQUEST_HEAP_CAPACITY)
		return (0);
	index = heap->size++;
	heap->items[index] = request;
	while (index > 0)
	{
		parent = (index - 1) / 2;
		if (!request_precedes(heap->items[index], heap->items[parent],
				scheduler))
			break ;
		swap_requests(&heap->items[index], &heap->items[parent]);
		index = parent;
	}
	return (1);
}

t_request	*request_heap_peek(t_request_heap *heap)
{
	if (heap->size == 0)
		return (NULL);
	return (heap->items[0]);
}

static void	repair_heap(t_request_heap *heap, size_t index,
		t_scheduler scheduler)
{
	size_t	parent;
	size_t	child;

	while (index > 0)
	{
		parent = (index - 1) / 2;
		if (!request_precedes(heap->items[index], heap->items[parent],
				scheduler))
			break ;
		swap_requests(&heap->items[index], &heap->items[parent]);
		index = parent;
	}
	child = index * 2 + 1;
	while (child < heap->size)
	{
		if (child + 1 < heap->size && request_precedes(
				heap->items[child + 1], heap->items[child], scheduler))
			child++;
		if (!request_precedes(heap->items[child], heap->items[index],
				scheduler))
			break ;
		swap_requests(&heap->items[index], &heap->items[child]);
		index = child;
		child = index * 2 + 1;
	}
}

int	request_heap_remove(t_request_heap *heap, t_request *request,
		t_scheduler scheduler)
{
	size_t	index;

	index = 0;
	while (index < heap->size && heap->items[index] != request)
		index++;
	if (index == heap->size)
		return (0);
	heap->size--;
	if (index != heap->size)
		heap->items[index] = heap->items[heap->size];
	heap->items[heap->size] = NULL;
	if (index < heap->size)
		repair_heap(heap, index, scheduler);
	return (1);
}
