#include "umalloc.h"
#include "csbrk.h"
#include <stdio.h>
#include <assert.h>
#include "ansicolors.h"

const char author[] = ANSI_BOLD ANSI_COLOR_RED "Panav Mhatre (pym245)" ANSI_RESET;

mem_block_header_t *free_heads[BIN_COUNT];
size_t bin_limits[BIN_COUNT - 1];

void add_to_bin(mem_block_header_t *block);

typedef struct region_header {
    struct region_header *next;
    void *end; // Pointer to the byte immediately after this region
} region_header_t;

static region_header_t *region_head = NULL;

/*
 * The following helpers can be used to interact with the mem_block_header_t
 * struct, they can be adjusted as necessary.
 */

/*
 * block_metadata - returns true if a block is marked as allocated.
 */
bool is_allocated(mem_block_header_t *block) {
    assert(block != NULL);
    return block->block_metadata & 0x1;
}

/*
 * allocate - marks a block as allocated.
 */
void allocate(mem_block_header_t *block) {
    assert(block != NULL);
    block->block_metadata |= 0x1;
}

/*
 * deallocate - marks a block as unallocated.
 */
void deallocate(mem_block_header_t *block) {
    assert(block != NULL);
    block->block_metadata &= ~0x1;
}

/*
 * get_size - gets the size of the block.
 */
size_t get_size(mem_block_header_t *block) {
    assert(block != NULL);
    return block->block_metadata & ~(ALIGNMENT-1);
}

/*
 * get_next - gets the next block.
 */
mem_block_header_t *get_next(mem_block_header_t *block) {
    assert(block != NULL);
    return block->next;
}


/*
 * get_payload - gets the payload of the block.
 */
void *get_payload(mem_block_header_t *block) {
    assert(block != NULL);
    return (void*)(block + 1);
}

/*
 * get_header - given a payload, returns the block.
 */
mem_block_header_t *get_header(void *payload) {
    assert(payload != NULL);
    return ((mem_block_header_t *)payload) - 1;
}

/*
* The following are helper functions that can be implemented to assist in your
* design, but they are not required. 
*/

/*
 * set_block_metadata
 * Optional helper method that can be used to initialize the fields for the 
 * memory block struct. 
 */
void set_block_metadata(mem_block_header_t *block, size_t size, bool alloc) {
  // Student TODO
}

/*
 * find - finds a free block that can satisfy the umalloc request.
 */
mem_block_header_t *find(size_t total_size) {
    if (total_size == 0) {
        return NULL;
    }
	size_t start_bin = select_bin(total_size);
    for (size_t i = start_bin; i < BIN_COUNT; i++) { //go through bins starting from the appropriate bin
        mem_block_header_t *current = free_heads[i];
        mem_block_header_t *prev = NULL;
        while (current != NULL) {
            if (get_size(current) >= total_size) {
                if (prev == NULL) {
                    free_heads[i] = current->next; // Update head of the bin
                } else {
                    prev->next = current->next; // Remove from free list
                }
                return current;
            }
            prev = current;
            current = current->next;
        }
    }
    return NULL; // No suitable block found
}

/*
 * extend - extends the heap if more memory is required.
 */
mem_block_header_t *extend(size_t size) {
    size_t total_required = ALIGN(size + sizeof(region_header_t));
    size_t request_size = (total_required > PAGESIZE) ? total_required : PAGESIZE;
    
    void *raw = csbrk(request_size);
    if (raw == NULL) {
        return NULL; 
    }
    region_header_t *r = (region_header_t *)raw;
    r->next = region_head;
    r->end = (char *)raw + request_size;
    region_head = r;

    mem_block_header_t *new_block = (mem_block_header_t *)(r + 1);
    size_t block_size = (size_t)((char *)r->end - (char *)new_block);

    new_block->block_metadata = block_size;
    new_block->next = NULL;

    return new_block;
}

/*
 * split - splits a given block in parts, one allocated, one free.
 */
mem_block_header_t *split(mem_block_header_t *block, size_t new_block_size) {
	size_t block_size = get_size(block);
    if (block_size < new_block_size + sizeof(mem_block_header_t) + ALIGNMENT) {
        return block; //No need to split
    }
    size_t remaining_size = block_size - new_block_size;
    block->block_metadata = new_block_size | (block->block_metadata & 0x1); // Update size and keep allocation status

    mem_block_header_t *new_block = (mem_block_header_t *)((char *)block + new_block_size);
    new_block->block_metadata = remaining_size; // Mark as free
    new_block->next = NULL;

    add_to_bin(new_block); // Add the remaining free block to the appropriate bin
    
    return block;
}

/*
* The following are functions that are required to be implemented for correctness. 
*/

/*
 * select_bin - selects a free list bin to use based on the 
 * block size. Returns an index
 * REQUIRED   
 */
size_t select_bin(size_t size) {
    for (size_t i = 0; i < BIN_COUNT - 1; i++) {
        if (size <= bin_limits[i]) {
            return i;
        }
    }
    return BIN_COUNT - 1; // Returns 5 for any size larger than the last limit
}

void add_to_bin(mem_block_header_t *block) {
    size_t size = get_size(block);
    size_t bin_idx = select_bin(size);

    mem_block_header_t *current = free_heads[bin_idx];
    mem_block_header_t *prev = NULL;
    while (current != NULL && get_size(current) < size) {
        prev = current;
        current = current->next;
    }
    if (prev == NULL) {
        block->next = free_heads[bin_idx];
        free_heads[bin_idx] = block;
    } else {
        block->next = current;
        prev->next = block;
    }
}


/**
 * set_bin_limits - initializes global bin_limits[] array
 * Set the limit as the max sized block you can allocate using a block
 * from that bin
 * REQUIRED
 */
void set_bin_limits() {
    bin_limits[0] = 64;    // Bin 0: blocks <= 64 bytes
    bin_limits[1] = 128;   // Bin 1: 65 - 128 bytes
    bin_limits[2] = 256;   // Bin 2: 129 - 256 bytes
    bin_limits[3] = 512;   // Bin 3: 257 - 512 bytes
    bin_limits[4] = 1024;  // Bin 4: 513 - 1024 bytes
    // Bin 5 > 1024 bytes
}


/**
 * coalesce - attempts to coalesce within a single bin
 * returns false if no coalesce is done at all, else return true
 * REQUIRED
 */
bool coalesce() {
    bool did_coalesce = false;

    for (int i = 0; i < BIN_COUNT; i++) {
        free_heads[i] = NULL;
    }

    region_header_t *cur_reg = region_head;
    while (cur_reg != NULL) {
        mem_block_header_t *curr = (mem_block_header_t *)(cur_reg + 1);

        while ((void *)curr < cur_reg->end) {
            size_t curr_sz = get_size(curr);
            mem_block_header_t *next = (mem_block_header_t *)((char *)curr + curr_sz);

            // 1. Can we merge?
            if (!is_allocated(curr) && (void *)next < cur_reg->end && !is_allocated(next)) {
                size_t next_sz = get_size(next);
                curr->block_metadata = (curr_sz + next_sz); 
                did_coalesce = true;
                // Stay on 'curr' to see if we can merge with the NEW next block
                continue; 
            }

            // 2. If we reach here, we are DONE with the 'curr' block (merged or not)
            // If it's free, put it back in the bins now.
            if (!is_allocated(curr)) {
                curr->next = NULL;
                add_to_bin(curr);
            }

            // 3. Move to the next physical block
            curr = next;
        }
        cur_reg = cur_reg->next;
    }
    return did_coalesce;
}

void debug_arena_blocks() {
    region_header_t *cur_reg = region_head;
    int r_count = 0;

    // 1. Loop through each 'Arena' (Region)
    while (cur_reg != NULL) {
        fprintf(stderr, "--- ARENA %d [%p to %p] ---\n", r_count++, (void*)cur_reg, cur_reg->end);

        // 2. Start at the first block (skipping the region header)
        mem_block_header_t *curr = (mem_block_header_t *)(cur_reg + 1);

        // 3. Jump from block header to block header
        while ((void *)curr < cur_reg->end) {
            size_t size = get_size(curr);
            bool alloc = is_allocated(curr);

            fprintf(stderr, "  Block at %p: Size %zu, Status: %s\n", 
                    (void*)curr, size, alloc ? "ALLOCATED" : "FREE");

            // 4. THE JUMP: Move exactly 'size' bytes forward to the next header
            curr = (mem_block_header_t *)((char *)curr + size);
        }
        
        // Move to the next non-contiguous arena
        cur_reg = cur_reg->next;
    }
}

/*
 * uinit - Used initialize metadata required to manage the heap
 * along with allocating initial memory.
 * REQUIRED
 */
int uinit() {
    set_bin_limits();
    for (int i = 0; i < BIN_COUNT; i++) {
        free_heads[i] = NULL;
    }
    void *raw = csbrk(PAGESIZE);
    if (raw == NULL) {
        return -1; // csbrk failed
    }

    region_header_t *r = (region_header_t *)raw;
    r->next = NULL;
    r->end = (char *)raw + PAGESIZE;
    region_head = r;

    mem_block_header_t *initial_block = (mem_block_header_t *)(r + 1);
    size_t block_size = (size_t)((char *)r->end - (char *)initial_block);
    initial_block->block_metadata = block_size; // Mark as free
    initial_block->next = NULL;

    add_to_bin(initial_block); // Add the initial block to the appropriate bin
    // debug_arena_blocks();
    return 0;
}


/*
 * umalloc -  allocates size bytes and returns a pointer to the allocated memory.
 * REQUIRED
 */
void *umalloc(size_t size) {
	if (size == 0) {
		size = 1;
	}
    size_t total_size = ALIGN(size + sizeof(mem_block_header_t));
    mem_block_header_t *block = find(total_size);

    if (block == NULL) {
        coalesce();
        block = find(total_size);
    }

    if (block == NULL) {
        block = extend(total_size);
        if (block == NULL) {
            return NULL; // Failed to extend heap
        }
    } 
    
    block = split(block, total_size);
    allocate(block);
    return get_payload(block);
}

/**
 * ufree - frees the memory space pointed to by ptr.
 * ptr - pointer to payload of the memory to be freed, 
 * must have been called by a previous malloc call.
 * REQUIRED
 */
void ufree(void *ptr) {
    if (ptr == NULL) {
        return; // No action for NULL pointer
    }
    mem_block_header_t *block = get_header(ptr);
    deallocate(block);
    add_to_bin(block);
}