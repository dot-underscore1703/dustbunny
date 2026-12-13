#ifndef TOKENS_H
#define TOKENS_H

#include "arena.h"
#include <stdlib.h>

typedef enum {
	TOKEN_TEXT,
	TOKEN_QUOTE,
	TOKEN_DBLQUOTE,
	TOKEN_NEWLINE,
	TOKEN_SPACE,
	TOKEN_SEMICOLON,
	TOKEN_PIPE,
	TOKEN_DBLPIPE,
	TOKEN_BRACKETIN,
	TOKEN_BRACKETOUT,
	TOKEN_EQUALS,
	TOKEN_AMPERSAND,
	TOKEN_DBLAMPERSAND,
	TOKEN_UNKNOWN
} TokenType;

typedef ArenaAlloc TokenPtr;

typedef struct Token {
	ArenaAlloc value; // string value for storing text derived from user input
	TokenType type;   // token type
	size_t val_len;   // the length of said text stored.
} Token;

int token_arena_init(size_t size);
void token_arena_destroy();
void token_arena_clear();

TokenPtr token_new(TokenType type, char *value);

char *token_type_as_str(char *buffer, size_t buffer_len, Token *token);

#endif
