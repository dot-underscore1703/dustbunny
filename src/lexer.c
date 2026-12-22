#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/cdefs.h>

#include "arena.h"
#include "debug.h"
#include "tokens.h"

#define SET_QUOTES(quotes) state.in_quotes = quotes

// TODO: I swear I wrote a TODO about switching the functions to use LexerState instead of lots of
// params Find that TODO, and remove it (if it exists)

enum Quotations {
	NO_QUOTES,     // Since we haven't assigned a custom value to this, its the same as 0, which
	               // makes it falsy. This means we can still use (!state.in_quotes) and
	               // (state.quotes).
	SINGLE_QUOTES, // These have the values of 1 and
	DOUBLE_QUOTES  // 2 though, so they are truthy.
};

struct LexerState {
	enum Quotations in_quotes;
	size_t tokens_written;
	bool first_token;

	size_t tmp_text_size;
	char *tmp_text_buf;
	size_t text_written;
};

static int write_and_realloc(struct LexerState *state, char to_write) {
	dustbunny_debug("appending char '%c' to data", to_write);

	if (state->text_written + 1 > state->tmp_text_size) {
		dustbunny_debug("buffer cant support more data, reallocating");

		// avoid memory leak by using temporary pointer
		char *tmp = realloc(state->tmp_text_buf, state->tmp_text_size *= 2);
		if (!tmp) {
			// ya probably fucked but lets not make assumptions.
			dustbunny_debug("reallocation failed");
			return 1;
		}

		// we have confirmed the temporary is safe to use so we give back to buffer and
		// discard pointer
		state->tmp_text_buf = tmp;
		tmp = NULL;
	}

	state->tmp_text_buf[state->text_written++] = to_write;
	return 0;
}

static void finalise_and_write_token(struct LexerState *state, TokenPtr *token_buffer) {
	dustbunny_debug("finalising for token write.");

	// null-terminate token and write to list
	write_and_realloc(state, '\0');

	token_buffer[state->tokens_written++] = token_new(TOKEN_TEXT, state->tmp_text_buf);

	// clean up and reset temporaries to be reused.
	state->tmp_text_size = 32;
	state->text_written = 0;

	free(state->tmp_text_buf);
	state->tmp_text_buf = malloc(state->tmp_text_size);
	state->tmp_text_buf[0] = '\0';
	return;
}

int tokenise_input(TokenPtr *token_buffer, size_t buffer_len, char *input) {
	dustbunny_debug("tokenising input...");

	struct LexerState state;

	if (!token_buffer || buffer_len < 1) {
		return 1;
	}

	state.tokens_written = 0;

	// We only want TokenEquals tokens if we are on the first arg
	state.first_token = true;

	// Allocate space to temporarily hold the values for text tokens.
	state.tmp_text_size = 32;
	state.tmp_text_buf = malloc(state.tmp_text_size);
	state.text_written = 0;

	size_t input_len = strlen(input);

	for (size_t idx = 0; idx < input_len && input[idx] != '\0'; ++idx) {
		if (state.tokens_written + 1 > buffer_len) {
			TokenPtr *tmp = realloc(token_buffer, sizeof(TokenPtr) * (state.tokens_written *= 2));
			if (!tmp) {
				dustbunny_debug("Reallocation error");
				free(token_buffer);
				return 1;
			}

			token_buffer = tmp;
			tmp = NULL;
		}
		switch (input[idx]) {
		case ' ': {
			dustbunny_debug("found space");

			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}
			Token *last = arena_get_ptr(token_buffer[state.tokens_written - 1]);
			if (last->type == TOKEN_SPACE && !state.in_quotes) {
				continue;
			}
			if (state.tokens_written > 0 && token_buffer[state.tokens_written - 1].arena != NULL) {
				token_buffer[state.tokens_written++] = token_new(TOKEN_SPACE, NULL);
			}
			break;
		}
		case '\n': {
			dustbunny_debug("found newline");

			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			token_buffer[state.tokens_written++] = token_new(TOKEN_NEWLINE, NULL);
			break;
		}
		case '\'': {
			dustbunny_debug("found quote");

			if (state.in_quotes == DOUBLE_QUOTES) {
				write_and_realloc(&state, '\'');
				break;
			} else if (state.in_quotes == SINGLE_QUOTES) {
				SET_QUOTES(NO_QUOTES);
			} else if (state.in_quotes == NO_QUOTES) {
				SET_QUOTES(SINGLE_QUOTES);
			}

			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			token_buffer[state.tokens_written++] = token_new(TOKEN_QUOTE, NULL);

			break;
		}
		case '"': {
			dustbunny_debug("found dblquote");

			if (state.in_quotes == SINGLE_QUOTES) {
				write_and_realloc(&state, '"');
				break;
			} else if (state.in_quotes == DOUBLE_QUOTES) {
				state.in_quotes = NO_QUOTES;
			} else if (state.in_quotes == NO_QUOTES) {
				state.in_quotes = DOUBLE_QUOTES;
			}

			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			token_buffer[state.tokens_written++] = token_new(TOKEN_DBLQUOTE, NULL);

			break;
		}
		case '\\': {
			dustbunny_debug("found escape");

			// We shouldn't escape chars if in single quotes.
			// NOTE: this is a temp fix
			char to_write;
			if (state.in_quotes == SINGLE_QUOTES) {
				to_write = '\\';
				write_and_realloc(&state, (char)to_write);
			} else {
				if (idx + 1 < input_len) {
					to_write = input[++idx];

					write_and_realloc(&state, (char)to_write);
				}
			}

			break;
		}
		case '|': {
			dustbunny_debug("found pipe");

			if (state.in_quotes) {
				write_and_realloc(&state, '|');
				break;
			}
			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			// two consecutive pipes has its own token
			if (input[idx + 1] == '|') {
				token_buffer[state.tokens_written++] = token_new(TOKEN_DBLPIPE, NULL);
				++idx;
			} else {
				token_buffer[state.tokens_written++] = token_new(TOKEN_PIPE, NULL);
			}

			state.first_token = 0;
			break;
		}
		case '<': {
			dustbunny_debug("found bracketin");

			if (state.in_quotes) {
				write_and_realloc(&state, '<');
				break;
			}
			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			token_buffer[state.tokens_written++] = token_new(TOKEN_BRACKETIN, NULL);

			state.first_token = 0;
			break;
		}
		case '>': {
			dustbunny_debug("found bracketout");

			if (state.in_quotes) {
				write_and_realloc(&state, '>');
				break;
			}
			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			token_buffer[state.tokens_written++] = token_new(TOKEN_BRACKETOUT, NULL);

			state.first_token = 0;
			break;
		}
		case '=': {
			dustbunny_debug("found equals");

			if (state.in_quotes) {
				write_and_realloc(&state, '=');
				break;
			}
			if (state.first_token) {
				finalise_and_write_token(&state, token_buffer);

				token_buffer[state.tokens_written++] = token_new(TOKEN_EQUALS, NULL);
				state.first_token = 0;
			} else {
				write_and_realloc(&state, '=');
			}
			break;
		}

		case '&': {
			if (state.in_quotes) {
				write_and_realloc(&state, '&');
				break;
			}
			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}

			// two consecutive ampersands has its own token
			if (input[idx + 1] == '&') {
				token_buffer[state.tokens_written++] = token_new(TOKEN_DBLAMPERSAND, NULL);
				++idx;
			} else {
				token_buffer[state.tokens_written++] = token_new(TOKEN_AMPERSAND, NULL);
			}

			state.first_token = 0;
			break;
		}
		case '#': {
			if (state.in_quotes) {
				write_and_realloc(&state, '#');
				break;
			}
			if (state.text_written > 0) {
				finalise_and_write_token(&state, token_buffer);
			}
			// hahahaha fucking destroy EVERYTHING
			while (input[idx] != '\0' && input[idx] != '\n') {
				++idx;
				continue;
			}
			break;
		}

		default: {
			dustbunny_debug("defaulting");
			write_and_realloc(&state, input[idx]);
			break;
		}
		}
	}
	if (state.text_written > 0) {
		dustbunny_debug("cleaning up untokenised text");
		finalise_and_write_token(&state, token_buffer);
	}

	free(state.tmp_text_buf);

	token_buffer[state.tokens_written] = (TokenPtr){NULL};
	dustbunny_debug("Tokens written:%i", state.tokens_written);
	return 0;
}
