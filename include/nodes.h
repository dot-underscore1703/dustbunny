#ifndef NODES_H
#define NODES_H

#include "arena.h"
#include "tokens.h"

typedef enum NodeType {
	NODE_CMD,
	NODE_PIPE,
	NODE_REDIRECTIN,
	NODE_REDIRECTOUT,
	NODE_AND,
	NODE_OR,

	NODE_WTF,
} NodeType;

typedef enum RedirType { REDIR_IN, REDIR_OUT, REDIR_APPEND } RedirType;

typedef ArenaAlloc NodePtr;

typedef struct Redir {
	RedirType type;
	int fd;
	char *target;
} Redir;

typedef struct Node {
	NodeType type;

	union {
		struct {
			NodePtr *redirections;
			int redirect_count;

			char **argv;
			int argc;
		} command;

		struct {
			NodePtr lhs;
			NodePtr rhs;
		} binop;
	};
} Node;

void assign_node_arena(Arena a);

NodePtr create_command(char **argv);
void command_add_redirection(NodePtr n, RedirType type, int fd, char *target);
NodePtr create_binop(NodeType type, NodePtr lhs, NodePtr rhs);
NodeType get_type(Token tok);
char *get_type_str(Node node);

#endif
