#include "arena.h"
#include "debug.h"
#include "tokens.h"

typedef enum NodeType {
	NODE_ARG,
	NODE_PIPE,
	NODE_REDIRECTIN,
	NODE_REDIRECTOUT,
	NODE_AND,
	NODE_OR,

	NODE_WTF,
} NodeType;

struct binding_powers {
	int left;
	int right;
};
static const struct binding_powers binding_table[] = {
	[TOKEN_DBLPIPE] = {10, 11},   [TOKEN_DBLAMPERSAND] = {10, 11}, [TOKEN_PIPE] = {20, 21},
	[TOKEN_BRACKETIN] = {30, 31}, [TOKEN_BRACKETOUT] = {30, 31},   [TOKEN_TEXT] = {40, 41},
};

typedef ArenaAlloc NodePtr;

typedef struct Node {
	NodePtr lhs; // Our left
	NodePtr rhs; // and right nodes

	NodeType type;

	char *text; // Where we store text from actual commands. Null on types other than NODE_ARG
} Node;

Arena node_arena;

int node_arena_init(size_t size) {
	ArenaResult result = arena_create(size * sizeof(Node), 8);
	if (!result.success) {
		dustbunny_debug("failure creating arena for ast nodes");
		return 1;
	}

	node_arena = result.arena;
	return 0;
}

static NodePtr create_node(NodeType type, NodePtr lhs, NodePtr rhs) {
	ArenaAllocResult result = arena_alloc(&node_arena, sizeof(Node));
	if (!result.success) {
		return (NodePtr){NULL};
	}

	Node *ptr = arena_get_ptr(result.alloc);
	ptr->type = type;
	ptr->lhs = lhs;
	ptr->rhs = rhs;

	return result.alloc;
}

static NodeType get_type(Token tok) {
	switch (tok.type) {
	case TOKEN_TEXT:
		return NODE_ARG;
	case TOKEN_DBLAMPERSAND:
		return NODE_AND;
	case TOKEN_DBLPIPE:
		return NODE_OR;
	case TOKEN_PIPE:
		return NODE_PIPE;
	case TOKEN_BRACKETIN:
		return NODE_REDIRECTIN;
	case TOKEN_BRACKETOUT:
		return NODE_REDIRECTOUT;
	default:
		return NODE_WTF;
	}
}
