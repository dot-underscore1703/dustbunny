#include <stdio.h>
#include <string.h>

#include "arena.h"
#include "debug.h"
#include "nodes.h"
#include "tokens.h"

#define NULL_NODEPTR (NodePtr){NULL, -1, -1}

int parser_init(size_t arena_size) {
	ArenaResult result = arena_create(arena_size * sizeof(Node), 8);
	if (!result.success) {
		dustbunny_debug("failure creating arena for ast nodes");
		return 1;
	}

	assign_node_arena(result.arena);

	return 0;
}

NodePtr parse_tokens(TokenPtr *tokens) {
	char **argv = malloc(sizeof(char *) * 64);
	int argc = 0;

	for (int i = 0; tokens[i].arena != NULL; ++i) {
		Token *token = arena_get_ptr(tokens[i]);
		switch (token->type) {
		case TOKEN_TEXT: {
			char *tokstr = arena_get_ptr(token->value);
			if (!tokstr) continue;
			char *copy = malloc(strlen(tokstr) + 1);
			argv[argc++] = strcpy(copy, tokstr);
			break;
		}
		default:
			continue;
		}
	}
	argv[argc] = NULL;

	NodePtr command = create_command(argv);

	return command;
}
