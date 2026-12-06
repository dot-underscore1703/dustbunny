// ==================================
// TOKENS.C - IM KINDA THE TOKEN TYPE
// ==================================

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "debug.h"

typedef enum {
	TokenText,
	TokenQuote,
	TokenDblQuote,
	TokenNewline,
	TokenSpace,
	TokenSemicolon,
	TokenPipe,
	TokenDblPipe,
	TokenBracketIn,
	TokenBracketOut,
	TokenEquals,
	TokenAmpersand,
	TokenDblAmpersand,
	TokenUnknown
} TokenType;

typedef struct Token {
	TokenType type;
	char *value;
	size_t val_len;
} Token;

//
// TOKEN FUNCTIONS
//

Arena token_arena_init(size_t size) {
	ArenaResult result = arena_create(size, 8);
	if (!result.success) {
		dustbunny_debug("failure initialising token arena");
		return (Arena){0};
	}

	return result.arena;
}

void token_arena_destroy(Arena *arena) {
	arena_free(arena);
	return;
}

/// Create new token
Token *token_new(Arena *arena, TokenType type, char *value) {
	size_t token_size = sizeof(Token);

	dustbunny_debug("creating new token with size of %zu", token_size);

	ArenaAlloc result = arena_alloc(arena, sizeof(Token));
	if (!result.success) {
		dustbunny_debug("failed to allocate space for token");
		return NULL;
	}

	Token *new_token = result.ptr;

	// Token type is important so the parser knows how to use the token when constructing the
	// AST
	new_token->type = type;

	if (value) {
		char *tmp = strdup(value);
		if (!value) {
			dustbunny_debug("error duplicating strink for token value");
		}
		new_token->value = tmp;
		new_token->val_len = strlen(value);

		tmp = NULL;
	} else {
		new_token->value = NULL;
		new_token->val_len = -1;
	}
	return new_token;
}

/// Get the type of the Token* passed to the function as a string. Useful for debugging.
char *token_type_as_str(char *buffer, size_t buffer_len, Token *token) {
	dustbunny_debug("getting token type as string");

	// we dont malloc our own string here because if the user doesnt allocate it, they shouldnt
	// be responsible for freeing it either so we use the two params buffer and buffer_len

	// Since the caller may not know what type the Token is, we will just check to make sure
	// that the buffer is sufficient for the largest type string they could possibly get
	if (buffer_len < 19) {
		dustbunny_debug("buffer size not large enough to hold string");
		return NULL;
	}

	// Check that token isnt null
	if (token == NULL) {
		dustbunny_debug("token was null");
		return NULL;
	}

	switch (token->type) {
	case TokenText:
		buffer = strcpy(buffer, "TokenText");
		break;
	case TokenQuote:
		buffer = strcpy(buffer, "TokenQuote");
		break;
	case TokenDblQuote:
		buffer = strcpy(buffer, "TokenDblQuote");
		break;
	case TokenNewline:
		buffer = strcpy(buffer, "TokenNewline");
		break;
	case TokenSpace:
		buffer = strcpy(buffer, "TokenSpace");
		break;
	case TokenSemicolon:
		buffer = strcpy(buffer, "TokenSemicolon");
		break;
	case TokenPipe:
		buffer = strcpy(buffer, "TokenPipe");
		break;
	case TokenDblPipe:
		buffer = strcpy(buffer, "TokenDblPipe");
		break;
	case TokenBracketIn:
		buffer = strcpy(buffer, "TokenBracketIn");
		break;
	case TokenBracketOut:
		buffer = strcpy(buffer, "TokenBracketOut");
		break;
	case TokenEquals:
		buffer = strcpy(buffer, "TokenEquals");
		break;
	case TokenAmpersand:
		buffer = strcpy(buffer, "TokenAmpersand");
		break;
	case TokenDblAmpersand:
		buffer = strcpy(buffer, "TokenDblAmpersand");
		break;
	default:
		buffer = strcpy(buffer, "TokenUnknown");
		break;
	}

	dustbunny_debug("concluded token type as %s", buffer);
	return buffer;
}
