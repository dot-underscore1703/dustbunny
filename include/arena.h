#ifndef ARENA_H
#define ARENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Arena Allocator type
typedef struct {
	size_t size;
	size_t used;

	size_t alignment; // Alignment should always be 8, but have this here incase it varies
	void *data; // We use void* instead of a specific type because we want to use this for both
	            // tokens and AST nodes
} Arena;

/// The type returned when allocating space to the Arena.
typedef struct {
	const Arena
		*arena; // We include a pointer to the Arena so we dont have to pass arenas to arena_get_ptr
	uint32_t offset; // We store offsets instead of pointers to the arena so if we need to
	                 // reallocate the arena buffer, our pointers aren't invalidated.
	uint32_t size;
} ArenaAlloc;

// If this isn't self explanatory these types are used to check that things such as creating arenas,
// or allocating, actually succeeded.
typedef struct {
	Arena arena;
	bool success;
} ArenaResult;

typedef struct {
	ArenaAlloc alloc;
	bool success;
} ArenaAllocResult;

static void *arena_get_ptr(ArenaAlloc src) { return (uint8_t *)(src.arena->data + src.offset); }

ArenaResult arena_create(size_t size, size_t alignment);
ArenaAllocResult arena_alloc(Arena *arena, size_t size);
ArenaAllocResult arena_realloc(Arena *arena, ArenaAlloc src, size_t new_size);
void arena_clear(Arena *arena);
void arena_free(Arena *arena);

#endif
