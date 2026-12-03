#include "ft_malloc.h"

#ifdef USE_VALGRIND
# include <valgrind/memcheck.h>
#endif

t_malloc m;

t_zone *new_zone(void){
	printf("creating new zone of size %u\n", TINY_ZONE_SIZE);
	t_zone *new_zone = mmap(NULL, TINY_ZONE_SIZE, PROT_READ | PROT_WRITE,
					MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (new_zone == MAP_FAILED)
		return (NULL);
	new_zone->total_size = TINY_ZONE_SIZE;
	new_zone->next = NULL;

	// Il primo blocco parte subito dopo l'header t_zone
	new_zone->blocks = (t_block *)((char *)new_zone + sizeof(t_zone));
	new_zone->blocks->size = TINY_ZONE_SIZE - sizeof(t_zone) - sizeof(t_block);
	new_zone->blocks->is_free = 1;
	new_zone->blocks->next = NULL;
	return (new_zone);
}

void split_block(t_block *block, size_t size){
	printf("splitting zone of size %zu\n", size);
	if (block->size >= size + sizeof(t_block) + 16){
		t_block *next_block = (t_block *)((char *)(block + 1) + size);
		printf("next block size: %zu\n", block->size - size * sizeof(size_t));

		next_block->is_free = true;
		next_block->size = block->size - size - sizeof(t_block);
		next_block->next = block->next;

		block->size = size;
		block->next = next_block;
	}
}

void *check_tinyZones(size_t size){
	size = (size + 15) & ~15;

	if (m.g_zones == NULL)
		m.g_zones = new_zone();

	t_zone *temp_zone = m.g_zones;
	while (temp_zone){
		t_block *temp_block = temp_zone->blocks;
		
		while (temp_block){
			if (temp_block->is_free && temp_block->size >= size){
				split_block(temp_block, size);
				temp_block->is_free = false;
				return (void *)(temp_block + 1);
			}
			temp_block = temp_block->next;
		}
		if (temp_zone->next == NULL)
			temp_zone->next = new_zone();
		temp_zone = temp_zone->next;
	}

	return NULL;
}

void *ft_malloc(size_t size)
{
	void *raw_ptr = NULL;
	if (size == 0)
		return NULL;
	
	raw_ptr = check_tinyZones(size);
	
	return (raw_ptr);
}

void ft_free(void *ptr)
{
	if (!ptr)
		return;

	// Torna indietro di sizeof(t_block) per leggere l'header del blocco
	t_block *block = ((t_block *)ptr) - 1;
	block->is_free = 1;

	// Unisce con il blocco successivo se anche quello è libero
	if (block->next && block->next->is_free)
	{
		block->size += sizeof(t_block) + block->next->size;
		block->next = block->next->next;
	}
}