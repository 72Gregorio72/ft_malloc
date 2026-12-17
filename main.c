#include "ft_malloc.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

extern t_malloc m;

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static void zone_stats(t_zone *z, size_t *zones, size_t *mapped,
                       size_t *used_payload, size_t *free_payload, size_t *headers)
{
    while (z)
    {
        (*zones)++;
        *mapped += z->total_size;
        *headers += sizeof(t_zone);

        t_block *b = z->blocks;
        while (b)
        {
            *headers += sizeof(t_block);
            if (b->is_free)
                *free_payload += b->size;
            else
                *used_payload += b->size;
            b = b->next;
        }
        z = z->next;
    }
}

static size_t pick_size(unsigned int *seed)
{
    unsigned int r = rand_r(seed) % 100;

    if (r < 65) // 65% piccole (16 - 128 B)
        return 16 + (rand_r(seed) % 113);
    if (r < 92) // 27% medie (129 - 2048 B)
        return 129 + (rand_r(seed) % 1920);
    if (r < 98) // 6% medio-grandi (2049 - 16384 B)
        return 2049 + (rand_r(seed) % 14336);
    // 2% grandi (32 KB - 512 KB)
    return 32768 + (rand_r(seed) % 491520);
}

int main(void)
{
    enum { OPS = 20000, SLOTS = 500 };

    void   *ptrs[SLOTS] = {0};
    size_t  sizes[SLOTS] = {0};
    unsigned int seed = 42; // fisso: ogni run fa le stesse identiche operazioni

    size_t current_req = 0;
    size_t peak_req = 0;

    double start = now_ms();

    for (int i = 0; i < OPS; i++)
    {
        int idx = rand_r(&seed) % SLOTS;

        if (ptrs[idx])
        {
            ft_free(ptrs[idx]);
            current_req -= sizes[idx];
            ptrs[idx] = NULL;
            sizes[idx] = 0;
        }
        else
        {
            size_t sz = pick_size(&seed);
            ptrs[idx] = ft_malloc(sz);
            if (!ptrs[idx])
            {
                fprintf(stderr, "ft_malloc(%zu) -> NULL\n", sz);
                return 1;
            }
            sizes[idx] = sz;
            current_req += sz;
            if (current_req > peak_req)
                peak_req = current_req;
        }
    }

    double elapsed = now_ms() - start;

    size_t t_z = 0, t_map = 0, t_used = 0, t_free = 0, t_hdr = 0;
    size_t m_z = 0, m_map = 0, m_used = 0, m_free = 0, m_hdr = 0;
    size_t l_z = 0, l_map = 0, l_used = 0, l_free = 0, l_hdr = 0;

    zone_stats(m.tiny,   &t_z, &t_map, &t_used, &t_free, &t_hdr);
    zone_stats(m.medium, &m_z, &m_map, &m_used, &m_free, &m_hdr);
    zone_stats(m.large,  &l_z, &l_map, &l_used, &l_free, &l_hdr);

    size_t total_z      = t_z + m_z + l_z;
    size_t total_mapped = t_map + m_map + l_map;
    size_t total_used   = t_used + m_used + l_used;
    size_t total_free   = t_free + m_free + l_free;
    size_t total_hdr    = t_hdr + m_hdr + l_hdr;
    size_t wasted       = total_mapped - peak_req;
    double efficiency   = total_mapped ? (100.0 * peak_req / total_mapped) : 0.0;
    double waste_pct    = total_mapped ? (100.0 * wasted / total_mapped) : 0.0;

    printf("========================================\n");
    printf("N = %d | M = %d\n", N, M);
    printf("TINY_ZONE_SIZE   = %zu B\n", TINY_ZONE_SIZE);
    printf("MEDIUM_ZONE_SIZE = %zu B\n", MEDIUM_ZONE_SIZE);
    printf("----------------------------------------\n");
    printf("Tempo            : %.2f ms (%d ops)\n", elapsed, OPS);
    printf("Zone create      : %zu (TINY=%zu, MED=%zu, LARGE=%zu)\n",
           total_z, t_z, m_z, l_z);
    printf("Mappato totale   : %zu B (%.2f MB)\n", total_mapped, total_mapped / (1024.0 * 1024.0));
    printf("Picco richiesto  : %zu B (%.2f MB)\n", peak_req, peak_req / (1024.0 * 1024.0));
    printf("Usato a fine run : %zu B | Libero: %zu B | Header: %zu B\n",
           total_used, total_free, total_hdr);
    printf("Spreco (vs picco): %zu B (%.1f%%)\n", wasted, waste_pct);
    printf("Efficienza picco : %.1f%%\n", efficiency);
    printf("========================================\n");

    for (int i = 0; i < SLOTS; i++)
        ft_free(ptrs[i]);

    return 0;
}
