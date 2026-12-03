#ifndef HELPER_H
# define HELPER_H

# include <limits.h>
# include <string.h>
# include <unistd.h>
# include <sys/time.h>

size_t	ft_strlen(const char *s);
int		validate_args(int count, char **args);

#endif
