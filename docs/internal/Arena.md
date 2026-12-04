# Arena Allocator Documentation
## Arena structire
```c
typedef struct {
	void *data;
	size_t size;
	size_t used;

	size_t alignment
} Arena;
```
The Arena Allocator is used in Dustbunny for things like lexing input into tokens and parsing into nodes.
Compared to standard heap allocation, arena allocators excel in both speed and memory safety when it comes to allocating large blocks of similar objects (like tokens and nodes!).

It is made up of 4 fields.
The first field is the data, which like its name suggests, stores the data the arena allocator holds.
The second field is the size field, which holds the size of the arena.
Third is the used field, which holds how much of the arena is in use.
Finally, the last field is the alignment holds the alignment between each object in the arena. It should always be of value 8.
- Note: Alignment, which while slightly increasing memory usage, makes the arena much faster because everything is aligned to a 64 bit word.
- Note: Arena Allocator is such a cool name.

```c
typedef struct {
	Arena arena;
	bool success;	
} ArenaResult;
```
ArenaResult is made up of two simple fields.
It is used to confirm the results of Arena creation when pointers cannot be used (stopping the use of NULL).
The first field is the arena, which will be properly defined if success==true, otherwise it will just be (Arena){0}.
The second field is the success field, which will be false if arena creation failed, and true if it succeeded.

```c
typedef struct {
	void *ptr;
	bool success;
} ArenaAlloc;
```
ArenaAlloc is the same as ArenaResult but for arena allocation rather than arena creation.

## Arena Allocator operations
### arena_create
```c
ArenaResult arena_create(size_t size, size_t alignment)
```
arena_create: Create a new arena, specifying the size and alignment.
Takes a size_t and a size_t
The size paramater is how big you wish to make the arena.
The alignment paramater is what you want the data to be aligned to. (e.g if alignment of 8 each piece of data is aligned to 8 bytes)
Returns an ArenaResult with the success flag set to true on success, and false on failure.
Fails if malloc fails to allocate space for the arena.

### arena_alloc
```c
ArenaAlloc arena_alloc(Arena *arena, size_t size)
```
arena_alloc: Allocate data to the arena.
Takes an Arena* and a size_t
The arena parameter is the arena you wish to allocate to
The size parameter is how much data you wish to allocate.
Returns an ArenaAlloc with the success flag set to true on success, and false on failure.
Fails if the allocation exceeds the bounds of the arena.

### arena_realloc
```c
ArenaAlloc arena_realloc(Arena *arena, size_t new_size, void *src, size_t old_size)
```
Like arena_alloc except it REallocates data.
Takes an Arena*, size_t, void*, and a size_t
The arena param is the arena you are reallocating to
The new_size param is the new size of the data you are reallocating 
The src param is where the data you wish to reallocate is
The old_size param is the old size of the data you were allocating

Returns the same as arena_alloc.
Fails when arena_alloc fails.

### arena_clear
```c
void arena_clear(Arena *arena)
```
Sets the used field on the arena to 0 to be reused but does NOT clear the data or free the arena.
Takes an Arena*, which is the arena you are clearing.

### arena_free
```c
void arena_free(Arena *arena);
```
Calls free on the data of the arena.
Takes and Arena*, which is the arena you are freeing.
