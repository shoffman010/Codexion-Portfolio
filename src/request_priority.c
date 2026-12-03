#include "codexion.h"

int	request_precedes(const t_request *first, const t_request *second,
		t_scheduler scheduler)
{
	if (scheduler == EDF && first->deadline != second->deadline)
		return (first->deadline < second->deadline);
	if (first->ticket != second->ticket)
		return (first->ticket < second->ticket);
	return (first->coder->id < second->coder->id);
}
