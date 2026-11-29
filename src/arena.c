#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "debug.h"

// Arena allocators gon make this so much easier
typedef struct {
	void *data;			// We use void* instead of a specific type because we want to use this for both tokens and AST nodes
	size_t size;
	size_t used;

	size_t alignment;	// Alignment should always be 8, but have this here incase it varies
} Arena;

// If this isn't self explanatory these types are used to check that things such as creating arenas, or allocating, actually succeeded.
typedef struct {
	Arena arena;
	bool success;	
} ArenaResult;	

typedef struct {
	void *ptr;
	bool success;
} ArenaAlloc;

//
// ARENA FUNCTIONS
//

/// Create a new arena, specifying the size and alignment.
ArenaResult arena_create(size_t size, size_t alignment) {
	Arena out = {0};

	out.data = malloc(size);
	if(!out.data){
		dustbunny_debug("error allocating space for arena");
		return (ArenaResult){out,  false}; 
	}

	out.size = size;
	out.used = 0;

	out.alignment = alignment;

	return (ArenaResult){out, true};
}

/// Allocate data to the arena.
ArenaAlloc arena_alloc(Arena *arena, size_t size) {
	// This speeds up searching the arena at the cost of a few wasted bytes
	// Todo: Modulo is slow, can we replace it?
	size_t alignment = (arena->alignment - (arena->used % arena->alignment)) % arena->alignment;

	// This calculates the pointer location based on the alignment.
	// Todo: I hate pointer arithmetic, find an alternative if possible.
	void *ptr = (uint8_t*)arena->data + arena->used + alignment;
	size_t offset = arena->used + alignment;

	if(offset > arena->size || size > arena->size - offset) 
		// Out of bounds
		return (ArenaAlloc){NULL,false};

	arena->used += size + alignment;
	return (ArenaAlloc){ptr, true};
}

ArenaAlloc arena_realloc(Arena *arena, size_t new_size, void *src, size_t old_size) {
	ArenaAlloc out = arena_alloc(arena, new_size);
	if(!out.success) return (ArenaAlloc){NULL, false};

	void *ptr = memcpy(out.ptr, src, old_size < new_size ? old_size : new_size);
	return (ArenaAlloc){ptr, true};
}

void arena_clear(Arena *arena) {
	arena->used = 0;
	return;
}
void arena_free(Arena *arena) {
	free(arena->data);
	arena->data = NULL;
	arena->used = 0;
	arena->size = 0;
	arena->alignment = 0;
	return;
}
