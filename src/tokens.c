// ==================================
// TOKENS.C - IM KINDA THE TOKEN TYPE
// ==================================

#include "tokens.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "debug.h"

static Arena token_arena;

// safe strdup implementation
static ArenaAllocResult token_arena_strdup(Arena *arena, const char *str) {
	size_t len = strlen(str) + 1;
	ArenaAllocResult copy = arena_alloc(arena, len);
	if (!copy.success) return (ArenaAllocResult){0, false};

	memcpy(arena_get_ptr(copy.alloc), str, len);

	return copy;
}

//
// TOKEN FUNCTIONS
//

int token_arena_init(size_t size) {
	ArenaResult result = arena_create(size, 8);
	if (!result.success) {
		dustbunny_debug("failure initialising token arena");
		return 1;
	}

	token_arena = result.arena;
	return 0;
}

void token_arena_destroy() {
	arena_free(&token_arena);
	return;
}

void token_arena_clear() {
	arena_clear(&token_arena);
	return;
}

/// Create new token
TokenPtr token_new(TokenType type, char *value) {
	size_t token_size = sizeof(Token);

	dustbunny_debug("creating new token with size of %zu", token_size);

	ArenaAllocResult result = arena_alloc(&token_arena, sizeof(Token));
	if (!result.success) {
		dustbunny_debug("failed to allocate space for token");
		return (TokenPtr){NULL};
	}

	TokenPtr new_token = result.alloc;
	Token *ptr = arena_get_ptr(new_token);

	// Token type is important so the parser knows how to use the token when constructing the
	// AST
	ptr->type = type;

	if (value) {
		ArenaAllocResult tmp = token_arena_strdup(&token_arena, value);
		// if the above reallocates the arena we have to refreash our ref to ptr
		ptr = arena_get_ptr(new_token);

		if (!tmp.success) {
			return (TokenPtr){NULL};
		}
		ptr->value = tmp.alloc;
		ptr->val_len = strlen(value);
	} else {
		ptr->value = (TokenPtr){NULL};
		ptr->val_len = -1;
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
	case TOKEN_TEXT:
		buffer = strcpy(buffer, "TokenText");
		break;
	case TOKEN_QUOTE:
		buffer = strcpy(buffer, "TokenQuote");
		break;
	case TOKEN_DBLQUOTE:
		buffer = strcpy(buffer, "TokenDblQuote");
		break;
	case TOKEN_NEWLINE:
		buffer = strcpy(buffer, "TokenNewline");
		break;
	case TOKEN_SPACE:
		buffer = strcpy(buffer, "TokenSpace");
		break;
	case TOKEN_SEMICOLON:
		buffer = strcpy(buffer, "TokenSemicolon");
		break;
	case TOKEN_PIPE:
		buffer = strcpy(buffer, "TokenPipe");
		break;
	case TOKEN_DBLPIPE:
		buffer = strcpy(buffer, "TokenDblPipe");
		break;
	case TOKEN_BRACKETIN:
		buffer = strcpy(buffer, "TokenBracketIn");
		break;
	case TOKEN_BRACKETOUT:
		buffer = strcpy(buffer, "TokenBracketOut");
		break;
	case TOKEN_EQUALS:
		buffer = strcpy(buffer, "TokenEquals");
		break;
	case TOKEN_AMPERSAND:
		buffer = strcpy(buffer, "TokenAmpersand");
		break;
	case TOKEN_DBLAMPERSAND:
		buffer = strcpy(buffer, "TokenDblAmpersand");
		break;
	default:
		buffer = strcpy(buffer, "TokenUnknown");
		break;
	}

	dustbunny_debug("concluded token type as %s", buffer);
	return buffer;
}
