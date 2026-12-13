#include <stdlib.h> // malloc()
#include <string.h> // strlen()

#include "arena.h"
#include "debug.h"  // dustbunny_debug()
#include "tokens.h" // Token

// What the FUCK was I thinking writing this???
// Literally just prepending "state." to every variable in preprocess_tokens.
// If anyones looking at this comment and feeling bored, try making a
// pull request that updates the helper funcs to take a PreprocessorState
// variable so preprocess_tokens isn't so cluttered.

// Quotation state
enum Quotations {
	NO_QUOTES,
	SINGLE_QUOTES, // ''
	DOUBLE_QUOTES, // ""
};

struct PreprocessorState {
	enum Quotations in_quotes;

	size_t tokens_written;
	size_t max_tokens;
	TokenPtr *processed;

	char *tmp_text;
};

/// Calculate available size and append text to a string. Reallocates if necessary.
static char *add_and_realloc(char *to, char *from) {
	dustbunny_debug("adding text '%s' to temporary token string", from);

	size_t from_size = strlen(from);
	size_t to_size = strlen(to);

	// use a temporary for protection in case of realloc() failure
	char *tmp = realloc(to, to_size + from_size + 1);

	// make sure that reallocation worked
	if (!tmp) {
		dustbunny_debug("temporary reallocation failure");
		return NULL;
	}
	to = tmp;
	tmp = NULL;

	return strcat(to, from);
}

static char *expand_string(char *str, int quoting) {
	char *expanded = malloc(32);

	// so strlen doesnt fucking shit itself
	expanded[0] = '\0';

	for (size_t i = 0; i < strlen(str); ++i) {
		if (i == 0 && str[i] == '~' && quoting == NO_QUOTES) {
			switch (str[++i]) {
			case '/': {
				expanded = add_and_realloc(expanded, getenv("HOME"));
				char slash[] = {'/', '\0'};
				expanded = add_and_realloc(expanded, slash);
				break;
			}
			case '-': {
				expanded = add_and_realloc(expanded, getenv("PWD"));
				break;
			}
			case '+': {
				expanded = add_and_realloc(expanded, getenv("OLDPWD"));
				break;
			}
			case '\0': {
				expanded = add_and_realloc(expanded, getenv("HOME"));
				break;
			}
			default: {
				char terminated[] = {'~', str[i], '\0'};
				expanded = add_and_realloc(expanded, terminated);
			}
			}
		} else if (str[i] == '$' && quoting != SINGLE_QUOTES) {
			char *varstr = malloc(16);
			varstr[0] = '\0';

			while (str[i] != ' ' && str[i] != '\0' && str[i++] != '\n') {
				char terminated[] = {str[i], '\0'};
				varstr = add_and_realloc(varstr, terminated);
			}

			expanded = add_and_realloc(expanded, getenv(varstr));

			free(varstr);
		} else {
			char terminated[] = {str[i], '\0'};
			expanded = add_and_realloc(expanded, terminated);
		}
	}

	return expanded;
}

/// Take generated tokens and process them, returning new tokens.
TokenPtr *preprocess_tokens(TokenPtr *tokens) {
	dustbunny_debug("preprocessing tokens");

	struct PreprocessorState state;

	state.tokens_written = 0;

	state.max_tokens = sizeof(Token *) * 128;
	state.processed = malloc(state.max_tokens * sizeof(TokenPtr));

	state.tmp_text = malloc(32);

	// you would not believe how long it took for me to find the bug this is fixing
	state.tmp_text[0] = '\0';

	// 0 for no quotes, 1 for single quotes, 2 for double quotes.
	state.in_quotes = NO_QUOTES;

	while ((*tokens).arena) {
		if (state.tokens_written + 1 > state.max_tokens) {
			TokenPtr *tmp = realloc(state.processed, (state.max_tokens *= 2) * sizeof(TokenPtr));
			if (!tmp) {
				dustbunny_debug("Reallocation error");
				free(state.processed);

				return NULL;
			}

			state.processed = tmp;
			tmp = NULL;
		}
		Token *token = ((Token *)arena_get_ptr(*tokens));
		switch (token->type) {
		// THESE TOKENS ARE DISCARED IN PREPROCESSING.
		case TOKEN_QUOTE: {
			dustbunny_debug("found quote token");
			if (state.in_quotes == SINGLE_QUOTES) {
				state.in_quotes = NO_QUOTES;
			} else if (state.in_quotes == NO_QUOTES) {
				state.in_quotes = SINGLE_QUOTES;
			} else {
				char terminated[] = {'\'', '\0'};
				state.tmp_text = add_and_realloc(state.tmp_text, terminated);
			}

			break;
		}
		case TOKEN_DBLQUOTE: {
			dustbunny_debug("found dblquote token");
			if (state.in_quotes == DOUBLE_QUOTES) {
				state.in_quotes = NO_QUOTES;
			} else if (state.in_quotes == NO_QUOTES) {
				state.in_quotes = DOUBLE_QUOTES;
			} else {
				char terminated[] = {'"', '\0'};
				state.tmp_text = add_and_realloc(state.tmp_text, terminated);
			}
			break;
		}
		// THESE TOKENS ARE DISCARED IN PREPROCESSING.
		case TOKEN_SPACE: {
			dustbunny_debug("found space token");
			if (state.in_quotes) {
				char *even_more_temporary_text_buffer =
					malloc(strlen(state.tmp_text) +
					       2); // +2 because strlen doesnt count the terminator character,
				if (!even_more_temporary_text_buffer) { // which we need, and we are
				                                        // also adding a character
					dustbunny_debug("allocation error");
					return NULL;
				}

				if (!strcpy(even_more_temporary_text_buffer, state.tmp_text)) {
					dustbunny_debug("error copying string");
					return NULL;
				}

				if (!strcat(even_more_temporary_text_buffer, " ")) {
					dustbunny_debug("error catenating string");
					return NULL;
				}

				free(state.tmp_text);
				state.tmp_text = even_more_temporary_text_buffer;
				even_more_temporary_text_buffer = NULL;
				break;
			} else if (state.tmp_text && state.tmp_text[0] != '\0') {
				state.processed[state.tokens_written++] = token_new(TOKEN_TEXT, state.tmp_text);
				state.tmp_text[0] = '\0';
			}
			break;
		}
		case TOKEN_TEXT: {
			dustbunny_debug("found text token");

			if (state.in_quotes == SINGLE_QUOTES) {
				state.tmp_text = add_and_realloc(state.tmp_text, arena_get_ptr(token->value));
			} else {
				char *expanded_value = expand_string(arena_get_ptr(token->value), state.in_quotes);
				state.tmp_text = add_and_realloc(state.tmp_text, expanded_value);
				free(expanded_value);
			}
			break;
		}
		default: {
			dustbunny_debug("other token, appending");
			if (strlen(state.tmp_text) > 0) {
				state.processed[state.tokens_written++] = token_new(TOKEN_TEXT, state.tmp_text);
				state.tmp_text[0] = '\0';
			}
			state.processed[state.tokens_written++] =
				token_new(token->type, arena_get_ptr(token->value));
		}
		}
		++tokens;
	}
	size_t tmp_text_len = strlen(state.tmp_text);
	if (tmp_text_len > 0) {
		state.tmp_text[tmp_text_len] = '\0';
		dustbunny_debug("cleaning up unprocessed text");
		state.processed[state.tokens_written++] = token_new(TOKEN_TEXT, state.tmp_text);
	}

	free(state.tmp_text);
	state.processed[state.tokens_written] = (TokenPtr){NULL};
	return state.processed;
}
