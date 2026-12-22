#include "nodes.h"
#include "arena.h"
#include "debug.h"
#include "tokens.h"

#define NULL_NODEPTR (NodePtr){NULL, -1, -1}

Arena node_arena;

void assign_node_arena(Arena a) { node_arena = a; }

static NodePtr make_node() {
	ArenaAllocResult result = arena_alloc(&node_arena, sizeof(Node));
	if (!result.success) {
		return NULL_NODEPTR;
	}

	return result.alloc;
}

NodePtr create_command(char **argv) {
	NodePtr node = make_node();
	if (!node.arena) {
		dustbunny_debug("failure creating command node");
		return NULL_NODEPTR;
	}

	Node *ptr = arena_get_ptr(node);

	ArenaAllocResult result = arena_alloc(&node_arena, sizeof(NodePtr));
	if (!result.success) {
		dustbunny_debug("failure allocating arena space for command node redirections");
		return NULL_NODEPTR;
	}

	ArenaAlloc redirections = result.alloc;

	int i = 0;
	while (argv[i])
		++i;

	ptr->type = NODE_CMD;
	ptr->command.argv = argv;
	ptr->command.argc = i;
	ptr->command.redirect_count = 0;

	// we'll take this weird mixing of heap and arena allocation and move it to arena only when i
	// figure out exactly how to design that
	ptr->command.redirections =
		malloc(sizeof(NodePtr) *
		       4); // I really don't know how many redirections to expect but we will start with 4

	return node;
}

void command_add_redirection(NodePtr n, RedirType type, int fd, char *target) {
	Node *ptr = arena_get_ptr(n);

	ArenaAllocResult result = arena_alloc(&node_arena, sizeof(Redir));
	if (!result.success) {
		dustbunny_debug("failure allocating space for redirection");
	}

	NodePtr redir = result.alloc;

	ptr->command.redirections[ptr->command.redirect_count++] = redir;
}

NodePtr create_binop(NodeType type, NodePtr lhs, NodePtr rhs) {
	NodePtr node = make_node();
	if (!node.arena) {
		dustbunny_debug("failure creating binop node");
		return NULL_NODEPTR;
	}

	Node *ptr = arena_get_ptr(node);

	ptr->type = type;
	ptr->binop.lhs = lhs;
	ptr->binop.rhs = rhs;

	return node;
}

NodeType get_type(Token tok) {
	switch (tok.type) {
	case TOKEN_TEXT:
		return NODE_CMD;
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

char *get_type_str(Node node) {
	switch (node.type) {
	case NODE_AND:
		return "NODE_AND";
	case NODE_OR:
		return "NODE_OR";
	case NODE_CMD:
		return "NODE_CMD";
	case NODE_PIPE:
		return "NODE_PIPE";
	case NODE_REDIRECTIN:
		return "NODE_REDIRECTIN";
	case NODE_REDIRECTOUT:
		return "NODE_REDIRECTOUT";
	case NODE_WTF:
		return "NODE_WTF";
	}
}
