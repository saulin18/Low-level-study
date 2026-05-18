#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdint.h>
#include <unistd.h>

/**
 * Source: https://arjunsreedharan.org/post/148675821737/memory-allocators-101-write-a-simple-memory
 *		   https://0xkiire.com/memory-allocators/
 * POSIX Linux: uses sbrk(2).
 */

typedef char ALIGN[16];

typedef union header header_t;

union header
{
	struct
	{
		size_t size;
		header_t *next;
		unsigned is_free;
	} s;
	ALIGN stub;
};

header_t *head, *tail;
pthread_mutex_t global_malloc_lock = PTHREAD_MUTEX_INITIALIZER;

header_t *get_free_block(size_t size);

int main(int argc, char *argv[])
{
	(void)argc;
	(void)argv;
	return 0;
}

header_t *get_free_block(size_t size)
{

	if (!size)
	{
		return NULL;
	}

	header_t *curr = head;
	while (curr)
	{
		if (curr->s.is_free && curr->s.size >= size)
		{
			return curr;
		}
		curr = curr->s.next;
	}

	return NULL;
}

void *malloc(size_t size)
{

	if (!size)
	{
		return NULL;
	}

	size_t total_size;
	void *block;
	header_t *header;
	pthread_mutex_lock(&global_malloc_lock);
	header = get_free_block(size);

	if (header)
	{
		header->s.is_free = 0;
		pthread_mutex_unlock(&global_malloc_lock);
		return (void *)(header + 1);
	}

	// Align to page size for efficiency
    // size_t page_size = sysconf(_SC_PAGESIZE);
    // size_t aligned_size = ((total_size + page_size - 1) / page_size) * page_size;

	total_size = sizeof(header_t) + size;
	block = sbrk((intptr_t)total_size);

	if (block == (void *)-1)
	{
		pthread_mutex_unlock(&global_malloc_lock);
		return NULL;
	}

	header = block;
	header->s.size = size;
	header->s.is_free = 0;
	header->s.next = NULL;

	if (!head)
	{
		head = header;
	}
	if (tail)
	{
		tail->s.next = header;
	}
	tail = header;
	pthread_mutex_unlock(&global_malloc_lock);
	return (void *)(header + 1);
}

// // Split a block if it's significantly larger than needed
// static void split_block(block_t *block, size_t size) {
//     // Only split if the remaining space is large enough for a new block
//     if (block->size - size > sizeof(block_t) + 16) {
//         // Create new block for the remaining space
//         block_t *new_block = (block_t*)((char*)block + sizeof(block_t) + size);
//         new_block->size = block->size - size - sizeof(block_t);
//         new_block->is_free = 1;
//         new_block->next = block->next;
        
//         // Update original block
//         block->size = size;
//         block->next = new_block;
        
//         // Add new block to free list
//         new_block->next = free_list;
//         free_list = new_block;
//     }
// }

// void *malloc(size_t size) {
//     if (size == 0) {
//         return NULL;
//     }
    
//     // Align size to 8-byte boundary for performance
//     size = (size + 7) & ~7;
    
//     block_t *block = find_free_block(size);
    
//     if (block) {
//         // Found a suitable free block
//         split_block(block, size);
//         block->is_free = 0;
//     } else {
//         // Need to request more memory from OS
//         block = request_memory(size);
//         if (!block) {
//             return NULL;  // Allocation failed
//         }
//     }
    
//     // Return pointer to data area (after header)
//     return (void*)((char*)block + sizeof(block_t));
// }

// Coalesce adjacent free blocks
// static void coalesce_blocks(block_t *block) {
//      Coalesce with next block if it's free
//     if (block->next && block->next->is_free) {
//         block->size += sizeof(block_t) + block->next->size;
//         block->next = block->next->next;
//     }
    
//     // Coalesce with previous block if it's free
//     block_t *current = free_list;
//     while (current && current->next != block) {
//         current = current->next;
//     }
    
//     if (current && current->is_free) {
//         current->size += sizeof(block_t) + block->size;
//         current->next = block->next;
//         block = current;
//     }
// }

// void free(void *ptr) {
//     if (!ptr) {
//         return;
//     }
    
//     // Get block header from pointer
//     block_t *block = (block_t*)((char*)ptr - sizeof(block_t));
    
//     // Mark as free
//     block->is_free = 1;
    
//     // Add to beginning of free list
//     block->next = free_list;
//     free_list = block;
    
//     // Coalesce with adjacent blocks
//     coalesce_blocks(block);
// }

void free(void *block)
{

	if (!block)
	{
		return;
	}

	header_t *header, *tmp;
	void *program_break;
	pthread_mutex_lock(&global_malloc_lock);

	header = (header_t *)block - 1;

	program_break = sbrk(0);

	if ((char *)block + header->s.size == program_break && header == tail)
	{
		if (head == tail)
		{
			head = tail = NULL;
		}
		else
		{
			tmp = head;
			while (tmp)
			{

				if (tmp->s.next == tail)
				{
					tmp->s.next = NULL;
					tail = tmp;
					break;
				}
				tmp = tmp->s.next;
			}
		}

		sbrk(-(intptr_t)(sizeof(header_t) + header->s.size));
		pthread_mutex_unlock(&global_malloc_lock);
		return;
	}

	header->s.is_free = 1;
	pthread_mutex_unlock(&global_malloc_lock);
}

void *calloc(size_t num, size_t nsize)
{

	if (!num || !nsize)
	{
		return NULL;
	}

	size_t size = num * nsize;

	/* check mul overflow */
	if (nsize != size / num)
	{
		return NULL;
	}

	void *block = malloc(size);

	if (!block)
	{
		return NULL;
	}

	memset(block, 0, size);

	return block;
}

void *realloc(void *block, size_t size)
{

	if (!block || !size)
	{
		return malloc(size);
	}

	header_t *header = (header_t *)block - 1;

	if (header->s.size >= size)
	{
		return block;
	}

	void *new_block = malloc(size);

	if (!new_block)
	{
		return NULL;
	}

	memcpy(new_block, block, header->s.size);
	free(block);

	return new_block;
}
