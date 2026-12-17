#include "libft.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

size_t align_page(size_t n);

#ifndef N_RAW
# define N_RAW 128
#endif
#ifndef M_RAW
# define M_RAW 4096
#endif

#define ALIGN16(x) (((x) + 15) & ~15)

#define N ALIGN16(N_RAW)
#define M ALIGN16(M_RAW)

#define TINY_ZONE_SIZE   align_page(sizeof(t_zone) + 100 * (N + sizeof(t_block)))
#define MEDIUM_ZONE_SIZE align_page(sizeof(t_zone) + 100 * (M + sizeof(t_block)))


void *ft_malloc(size_t size);
void ft_free(void *ptr);

typedef struct s_block {
    size_t          size;    // Dimensione utile per l'utente
    bool            is_free; // 1 = libero, 0 = occupato
    struct s_block  *next;   // Prossimo blocco nella zona
    struct s_block  *prev;
} t_block;

typedef struct s_zone {
    size_t          total_size;
    t_block         *blocks; // Primo blocco dentro questa zona
    struct s_zone   *next;   // Eventuale zona successiva se questa si riempie
    struct s_zone  *prev;
} t_zone;

typedef struct s_malloc {
    void *ptr;
    size_t size;
    struct s_malloc *next;
    t_zone *tiny;
    t_zone *medium;
    t_zone *large;
} t_malloc;

