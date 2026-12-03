#include "ft_malloc.h"

int	main(void)
{
    char *p1;
    p1 = ft_malloc(1000);
    if (p1 == NULL)
        return (1);
    ft_strlcpy(p1, "Hello World111!", 1000);
    printf("%s\n", p1);
    // ft_free(p1);

    char *p2;
    p2 = ft_malloc(50);
    if (p2 == NULL)
        return (1);
    ft_strlcpy(p2, "Hello World222!", 50);
    printf("%s\n", p2);
    // ft_free(p2);
	return (0);
}
