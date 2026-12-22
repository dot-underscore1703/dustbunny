#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "arena.h"
#include "dustbunny.h"
#include "nodes.h"

int execute_ast(NodePtr root) {
	Node *ptr = arena_get_ptr(root);
	switch (ptr->type) {
	case NODE_CMD: {
		// execvp only takes null terminated argv
		ptr->command.argv[ptr->command.argc] = NULL;

		pid_t pid;
		pid = fork();

		int exit_status;

		if (pid == 0) {
			// child process maybe?
			if (execvp(ptr->command.argv[0], ptr->command.argv) == -1) {
				printf("%s: ", dustbunny_program_name);
				perror("execvp");
			}
		} else {
			do {
				waitpid(pid, &exit_status, WUNTRACED);
			} while (!WIFEXITED(exit_status) && !WIFSIGNALED(exit_status));
		}

		break;
	}
	default:
		// what
	}
	return 0;
}
