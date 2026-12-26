#ifndef DUSTBUNNY_H
#define DUSTBUNNY_H

#include <stdint.h>
#include <stdlib.h>

// If someone renames the dustbunny binary to say, 'db', they set argv0 to 'db' when they run
// dustbunny. This string holds the program name in argv0, so debug prints will print what the user
// wants it to.
extern char *dustbunny_program_name;

static inline uint32_t fnv1a_hash(uint8_t *data, size_t length) {
	uint32_t hash = 2166136261u;
	for (int i = 0; i < length; ++i) {
		hash ^= (uint8_t)data[i];
		hash *= 16777619u;
	}
	return hash;
}

#endif
