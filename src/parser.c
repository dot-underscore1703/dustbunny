#include <stdlib.h>

#include "debug.h"
#include "nodes.h"
#include "tokens.h"

// This is the scary part of the code... the AST.

static int left_binding_power(Token token) {
	switch (token.type) {
		case TokenText:
			return 0;
	
		case TokenBracketIn:
		case TokenBracketOut:
			return 1;

		case TokenPipe:
			return 2;

		case TokenDblPipe:
		case TokenDblAmpersand:
			return 3;

		case TokenAmpersand:
			return 4;

		default: 
			return -1;
	}
}

Node *create_syntax_tree(Token **tokens) {
	// This is the root of the tree. All nodes are children under this node.
	Node *root_node = node_new(NodeRoot, NULL);

	for(size_t i = 0; tokens[i] != NULL; ++i) {
		
	}

	return root_node;
}
