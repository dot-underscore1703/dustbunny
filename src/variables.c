// Bad code is back and this time it is NOT fucking around.

// This handles the storage of the shell variables.
// For efficiency, variables are stored in a hash table using a FNV hashing algorithm.
// If collisions occur, it will move the key to the next available slot to the right.
// If no available slots exist on the right, it will go back to the start and search left.
// As a last resort, it will use linear searching on collisions.

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "debug.h"

// We can't just use strings because we still need a way to store the string.
// You could argue that we do store the string because we store the hash,
// but in the event of a collission the string may not be stored at that index.
// which is why we use this struct, it also allows use to save if its exported or not
typedef struct ShellVar {
	char *key;
	char *value;
	bool exported;
	bool zombie;
} ShellVar;

typedef ArenaAlloc ShellVarPtr;

// macros used in hashing
#define OFFSET 0x811C9DC5
#define PRIME 0x01000193

/// Hashing function, used for hashing keys to find a suitable index for them. FNV.
static uint32_t hash_key(char *key) {
	uint32_t hash = OFFSET;

	while (*key != '\0') {
		hash ^= (uint8_t)*key++;
		hash *= PRIME;
	}

	return hash;
}

static Arena shellvar_arena;

size_t environment_size;      // set size with init_shellenv()
ShellVarPtr *shell_variables; // initialise in init_shellenv()
size_t stored_variables = 0;

/// Find a slot based on the type.
/// e for empty slot, t for taken slot
/// searching for taken slots will return the index where the variable is stored
/// searching for empty slots will return the index of the nearest empty slot to a key.
/// will return -1 on failure
static int find_slot(char type, char *key, uint32_t *output) {
	uint32_t idx = hash_key(key) % environment_size;

	// dont modify idx, it makes searching for free spots faster if we have to reverse direction
	// and move back
	uint32_t new_idx = idx;

	// Controls which way across we are looking for a free spot.
	// true = look right, otherwise look left. We will only look left if there is no available
	// spots to the right.
	bool direction = true;

	if (type == 'e') {
		// find the next empty slot to the right, if none exist, go back to the start and
		// search left
		// if the variables has zombie=true, we count that as an empty slot so it can be overwritten
		dustbunny_debug("%s %d", key, idx);
		while (shell_variables[new_idx].arena &&
		       ((ShellVar *)arena_get_ptr(shell_variables[new_idx]))->zombie != true) {
			if (direction == true) {
				if (new_idx + 1 < environment_size) {
					++new_idx;
				} else {
					// as stated before, changing direction will now
					// make us look leftwards
					direction = false;
					new_idx = idx; // instead of looking through all of
					               // the spaces we know arent free, go
					               // back to where we started.
				}
			} else {
				if (new_idx > 0) {
					--new_idx;
				} else {
					dustbunny_debug("i checked everywhere theres "
					                "nowhere to put this variable. "
					                "how did this happen.");
					return 1;
				}
			}
		}
		// new_idx should now definitely point to a free space.
	} else if (type == 't') {
		// find the key that matches the exact key, rather than just finding the key at the index
		while (strcmp(((ShellVar *)arena_get_ptr(shell_variables[new_idx]))->key, key) != 0) {
			if (direction == true) {
				if (new_idx + 1 < environment_size) {
					++new_idx;
				} else {
					direction = false;
					new_idx = idx;
				}
			} else {
				if (new_idx > 0) {
					--new_idx;
				} else {
					dustbunny_debug("too tired to write debug messages "
					                "but basically theres no key");
					return 1;
				}
			}
		}
		// new_idx should now definitely point to the variable
	}

	*output = new_idx;
	return 0;
}

/// Export keys into the environment
static int export_key(uint32_t idx) {
	((ShellVar *)arena_get_ptr(shell_variables[idx]))->exported = false;
	return 0;
}

/// Insert a key with key and value. Will overwrite existing values if overwrite is truthy.
static int insert_key(char *key, char *value, bool overwrite, bool exported) {
	dustbunny_debug("inserting new shell variable key");

	ArenaAllocResult result = arena_alloc(&shellvar_arena, sizeof(ShellVar));

	if (!result.success) {
		dustbunny_debug("error allocating space for shell variable");
		return 1;
	}

	ShellVarPtr new_var = result.alloc;
	ShellVar *ptr = arena_get_ptr(new_var);

	ptr->key = key;
	ptr->value = value;
	ptr->exported = exported;
	ptr->zombie = false;

	// this will give us the index of the closest empty slot next to key
	uint32_t idx;
	if (find_slot('e', key, &idx) == 1) {
		dustbunny_debug("error looking for slot");
		return 1;
	}

	shell_variables[idx] = new_var;

	return 0;
}

/// Remove a key from the shell variables array. Returns 1 if failure to find slot. 0 on success.
static int remove_key(char *key) {
	// notice the difference between this call and the call in the function above
	uint32_t idx;
	if (find_slot('t', key, &idx) == 1) {
		dustbunny_debug("error finding key to remove");
		return 1;
	}
	((ShellVar *)arena_get_ptr(shell_variables[idx]))->zombie = true;
	return 0;
}

/// Rehash all keys. I hope.
static int rehash_keys() {
	dustbunny_debug("rehashing keys (im scared)");
	for (size_t i = 0; i < environment_size; ++i) {
		ShellVar *ptr = ((ShellVar *)arena_get_ptr(shell_variables[i]));

		if (!ptr || ptr->zombie == true) continue;
		char *key = ptr->key;
		char *value = ptr->value;
		bool is_exported = ptr->exported;

		// this probably doesnt work.
		// infact thinking of the potential bug has demotivated me.
		remove_key(key);

		insert_key(key, value, true, is_exported);
	}
	return 0;
}

/// Allocate space for the shell environment and import environment variables.
int shellvar_init(char **envp, size_t size) {
	environment_size = size;
	shell_variables = calloc(environment_size, sizeof(ShellVarPtr));

	ArenaResult arena_result = arena_create(sizeof(ShellVarPtr), 8);
	if (!arena_result.success) {
		dustbunny_debug("error creating arena for shell variables");
		return 1;
	}
	shellvar_arena = arena_result.arena;
	ArenaAllocResult alloc_result =
		arena_alloc(&shellvar_arena, sizeof(ShellVarPtr) * environment_size);

	if (!alloc_result.success) {
		dustbunny_debug("error allocating space on arena for shell variables");
		return 1;
	}

	for (size_t i = 0; envp[i] != NULL; ++i) {
		char *key = strtok(envp[i], "="), *value = strtok(NULL, "=");
		if (insert_key(key, value, true, true)) {
			dustbunny_debug("failure inserting environment key to shell environment");
		}
	}

	return 0;
}

/// Add a shell variable to the environment, hash the key and store it.
int shellvar_add(char *key, char *value, bool overwrite, bool export) {
	dustbunny_debug("adding shell variable %s with value of %s", key, value);

	// this math gives us the usage as a percentage
	size_t env_usage = (stored_variables / environment_size) * 100;

	if (env_usage >= 70) {
		dustbunny_debug("shell variable buffer exceeded 70% usage, growing.");

		ShellVarPtr *tmp = realloc(shell_variables, environment_size *= 2);
		if (!tmp) {
			dustbunny_debug("critical shell variable reallocation failure");
			return 1;
		}

		shell_variables = tmp;
		tmp = NULL;
		rehash_keys();
	}

	if (insert_key(key, value, overwrite, export)) {
		dustbunny_debug("error inserting key");
		return 1;
	}

	return 0;
}

/// Sets shell variables to exported state.
int shellvar_export(char *key) {
	dustbunny_debug("exporting shellvar");

	uint32_t idx;

	if (find_slot('t', key, &idx)) {
		dustbunny_debug("error finding var to export");
		return 1;
	}

	if (export_key(idx)) {
		dustbunny_debug("error exporting variable");
		return 1;
	}

	return 0;
}

/// remove a shell variable.
int shellvar_remove(char *key) {
	dustbunny_debug("removing shell var");

	// what does this function even need to do bro why does it exist.
	// dont they do this in libc. i'll be fine, right?

	if (remove_key(key)) {
		dustbunny_debug("error removing variable");
		return 1;
	}

	return 0;
}

/// Get the value of a shell variable.
char *shellvar_get(char *key) {
	dustbunny_debug("finding value for %s shell variable", key);

	uint32_t idx;
	if (find_slot('t', key, &idx)) {
		dustbunny_debug("error looking up slot");
		return NULL;
	}

	return ((ShellVar *)arena_get_ptr(shell_variables[idx]))->value;
}
// Little bits like this is why I love programming.
// Until I don't, of course.
