#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

typedef struct Arena Arena;

typedef struct {
	Arena arena;
	bool success;	
} ArenaResult;	

typedef struct {
	void *ptr;
	bool success;
} ArenaAlloc;

ArenaResult arena_create(size_t size, size_t alignment);
ArenaAlloc arena_alloc(Arena *arena, size_t size);
ArenaAlloc arena_realloc(Arena *arena, size_t new_size, void *src, size_t old_size);
void arena_clear(Arena *arena);
void arena_free(Arena *arena);

#endif
