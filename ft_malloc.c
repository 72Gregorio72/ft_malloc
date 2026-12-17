#include "ft_malloc.h"

t_malloc m;

size_t align_page(size_t n) {
    size_t page = sysconf(_SC_PAGESIZE);
    return (n + page - 1) & ~(page - 1);
}

t_zone *new_zone(size_t size){

	// printf("Creating new zone of size %zu\n", size);

	t_zone *new_zone = mmap(NULL, size, PROT_READ | PROT_WRITE,
					MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (new_zone == MAP_FAILED)
		return (NULL);
	new_zone->total_size = size;

	// Il primo blocco parte subito dopo l'header t_zone
	new_zone->blocks = (t_block *)((char *)new_zone + sizeof(t_zone));
	new_zone->blocks->size = size - sizeof(t_zone) - sizeof(t_block);
	new_zone->blocks->is_free = 1;
	new_zone->next = NULL;
	new_zone->prev = NULL;
	new_zone->blocks->next = NULL;
	new_zone->blocks->prev = NULL;
	return (new_zone);
}

void split_block(t_block *block, size_t size){
	// // printf("comparing zone of size %zu | block size: %zu\n", size + sizeof(t_block) + 16, block->size);
	if (block->size >= size + sizeof(t_block) + 16){
		t_block *next_block = (t_block *)((char *)(block + 1) + size);

		next_block->is_free = true;
		next_block->size = block->size - size - sizeof(t_block);
		next_block->next = block->next;
		next_block->prev = block;

		// printf("next block created at %p with size %zu\n", next_block, next_block->size);

		if (block->next)
            block->next->prev = next_block;

		block->size = size;
		block->next = next_block;
		block->is_free = false;
	}
}

static void *find_free_block(t_zone *zone, size_t size) {
    while (zone) {
        t_block *b = zone->blocks;
        while (b) {
            if (b->is_free && b->size >= size) {
                split_block(b, size);
                b->is_free = false;
                return (void *)(b + 1);
            }
            b = b->next;
        }
        zone = zone->next;
    }
    return NULL;
}

void *check_zone(t_zone *zone, size_t size, size_t zone_size){
	size = (size + 15) & ~15;

	t_zone *temp_zone = zone;
	while (temp_zone){
		t_block *temp_block = temp_zone->blocks;
		
		while (temp_block){
			// printf("\nchecking block of size %zu | requested size: %zu | is_free: %d\n\n", temp_block->size, size, temp_block->is_free);
			if (temp_block->is_free && temp_block->size >= size){
				split_block(temp_block, size);
				temp_block->is_free = false;
				return (void *)(temp_block + 1);
			}
			temp_block = temp_block->next;
		}
		if (temp_zone->next == NULL) {
			temp_zone->next = new_zone(zone_size);
			if (!temp_zone->next)
				return NULL;
			temp_zone->next->prev = temp_zone;
		}
		temp_zone = temp_zone->next;
	}

	return NULL;
}

void *allocate_mem(size_t size){
	size = (size + 15) & ~15;
    size_t needed = size + sizeof(t_zone) + sizeof(t_block);
    void *ptr = NULL;

    if (size <= N) {
		if (!m.tiny)
            m.tiny = new_zone(TINY_ZONE_SIZE);
        ptr = find_free_block(m.tiny, size);
        if (!ptr)
            ptr = find_free_block(m.medium, size); // fallback su medium!
        if (ptr)
            return ptr;
        if (!m.tiny)
            m.tiny = new_zone(TINY_ZONE_SIZE);
        return check_zone(m.tiny, size, TINY_ZONE_SIZE);
    }
	else if (size <= M) {
		if (!m.medium)
			m.medium = new_zone(MEDIUM_ZONE_SIZE);
		return check_zone(m.medium, size, MEDIUM_ZONE_SIZE);
	}
	else
	{
		size_t zone_size = align_page(needed);
		t_zone *zone = new_zone(zone_size);
		if (!zone)
			return NULL;
		zone->blocks->is_free = false;
		zone->blocks->size = size;
		zone->next = m.large;
		if (m.large)
			m.large->prev = zone;
		m.large = zone;
		return (void *)(zone->blocks + 1);
	}
}

void *ft_malloc(size_t size)
{
	void *raw_ptr = NULL;
	if (size == 0)
		return NULL;
	
	raw_ptr = allocate_mem(size);

	// printf("tiny zones:\n");
	// t_zone *temp_zone = m.tiny;
	// while (temp_zone){
	// 	t_block *temp_block = temp_zone->blocks;
		
	// 	while (temp_block){
	// 		// printf("block size: %zu | is_free: %d\n", temp_block->size, temp_block->is_free);
	// 		temp_block = temp_block->next;
	// 	}
	// 	temp_zone = temp_zone->next;
	// }

	// // printf("medium zones:\n");
	// temp_zone = m.medium;
	// while (temp_zone){
	// 	t_block *temp_block = temp_zone->blocks;
		
	// 	while (temp_block){
	// 		// printf("block size: %zu | is_free: %d\n", temp_block->size, temp_block->is_free);
	// 		temp_block = temp_block->next;
	// 	}
	// 	temp_zone = temp_zone->next;
	// }

	// // printf("large zones:\n");
	// temp_zone = m.large;
	// while (temp_zone){
	// 	t_block *temp_block = temp_zone->blocks;
		
	// 	while (temp_block){
	// 		// printf("block size: %zu | is_free: %d\n", temp_block->size, temp_block->is_free);
	// 		temp_block = temp_block->next;
	// 	}
	// 	temp_zone = temp_zone->next;
	// }
	
	return (raw_ptr);
}

static t_zone *find_zone(t_zone **head, t_zone *zone, void *ptr)
{
    while (zone)
    {
        char *start = (char *)zone;
        char *end = start + zone->total_size;
        if ((char *)ptr >= start && (char *)ptr < end)
            return zone;
        zone = zone->next;
    }
    (void)head;
    return NULL;
}

static void unmap_zone(t_zone **head, t_zone *zone)
{
    if (zone->prev)
        zone->prev->next = zone->next;
    else
        *head = zone->next;
    if (zone->next)
        zone->next->prev = zone->prev;
    munmap(zone, zone->total_size);
}


void ft_free(void *ptr) {

	t_zone **head = NULL;
	t_zone  *zone;
    t_block *block;

    if (!ptr){
        return;
	}
	
	if ((zone = find_zone(&m.large, m.large, ptr)))
        head = &m.large;
    else if ((zone = find_zone(&m.tiny, m.tiny, ptr)))
        head = &m.tiny;
    else if ((zone = find_zone(&m.medium, m.medium, ptr)))
        head = &m.medium;
    else{
        return;
	}


	if (head == &m.large)
    {
        unmap_zone(head, zone);
        return;
    }

    block = ((t_block *)ptr) - 1;
    block->is_free = true;

    // Coalescing avanti
    if (block->next && block->next->is_free)
    {
        block->size += sizeof(t_block) + block->next->size;
        block->next = block->next->next;
        if (block->next)
            block->next->prev = block;
    }

    // Coalescing indietro
    if (block->prev && block->prev->is_free)
    {
        block->prev->size += sizeof(t_block) + block->size;
        block->prev->next = block->next;
        if (block->next)
            block->next->prev = block->prev;
        block = block->prev;
    }

    // Restituisci la zona al kernel solo se è vuota e ne hai almeno un'altra
    if (!block->prev && !block->next && (zone->prev || zone->next))
        unmap_zone(head, zone);
	
}
