#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "debug.h"

// Arena allocators gon make this so much easier

/// Create a new arena, specifying the size and alignment.
ArenaResult arena_create(size_t size, size_t alignment) {
	Arena out = {0};

	out.data = malloc(size);
	if (!out.data) {
		dustbunny_debug("error allocating space for arena");
		return (ArenaResult){out, false};
	}

	out.size = size;
	out.used = 0;

	out.alignment = alignment;

	return (ArenaResult){out, true};
}

/// Allocate data to the arena.
ArenaAllocResult arena_alloc(Arena *arena, size_t size) {
	// This speeds up searching the arena at the cost of a few wasted bytes
	// Todo: Modulo is slow, can we replace it?
	size_t alignment = (arena->alignment - (arena->used % arena->alignment)) % arena->alignment;

	// This calculates the offset based on the alignment.
	uint32_t offset = arena->used + alignment;

	if (offset > arena->size || size > arena->size - offset) {
		// Reallocate arena when requested data overflows the arena size
		size_t new_size = arena->size;
		while (new_size <= offset + size)
			new_size *= 2;
		void *tmp = realloc(arena->data, new_size);
		if (!tmp) return (ArenaAllocResult){NULL};
		arena->data = tmp;
		tmp = NULL;
	}

	arena->used += size + alignment;
	return (ArenaAllocResult){(ArenaAlloc){arena, offset}, true};
}

ArenaAllocResult arena_realloc(Arena *arena, ArenaAlloc src, size_t new_size) {
	ArenaAllocResult out = arena_alloc(arena, new_size);
	if (!out.success) return (ArenaAllocResult){NULL, false};

	memcpy(arena_get_ptr(out.alloc), arena_get_ptr(src), new_size < src.size ? new_size : src.size);

	return (ArenaAllocResult){out.alloc, true};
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
