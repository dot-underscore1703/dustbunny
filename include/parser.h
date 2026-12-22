#ifndef PARSER_H
#define PARSER_H

#include "arena.h"
#include "nodes.h"
#include "tokens.h"

int parser_init(size_t arena_size);
NodePtr parse_tokens(TokenPtr *tokens);

#endif
