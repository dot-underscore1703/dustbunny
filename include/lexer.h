#ifndef LEXER_H
#define LEXER_H

#include "tokens.h"
#include <stddef.h>

size_t tokenise_input(TokenPtr *token_buffer, size_t buffer_len, char *input);

#endif
