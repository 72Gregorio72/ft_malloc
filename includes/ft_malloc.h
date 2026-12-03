#include "libft.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#define TINY_ZONE_SIZE 4096 * 32

void *ft_malloc(size_t size);
void ft_free(void *ptr);

typedef struct s_block {
    size_t          size;    // Dimensione utile per l'utente
    bool            is_free; // 1 = libero, 0 = occupato
    struct s_block  *next;   // Prossimo blocco nella zona
} t_block;

typedef struct s_zone {
    size_t          total_size;
    t_block         *blocks; // Primo blocco dentro questa zona
    struct s_zone   *next;   // Eventuale zona successiva se questa si riempie
} t_zone;

typedef struct s_malloc {
    void *ptr;
    size_t size;
    struct s_malloc *next;
    t_zone *g_zones;
} t_malloc;

