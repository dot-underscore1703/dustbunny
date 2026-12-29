// =======================================================
// MAIN.C - HANDLE ARGS, READ INPUT TO TOKENISE AND LAUNCH
// =======================================================

#include <getopt.h>
#include <stdbool.h>
#include <stdio.h>  // printf()
#include <stdlib.h> // strcmp(), free()
#include <unistd.h>

#include <readline/history.h>  // add_history()
#include <readline/readline.h> // readline()

#include "arena.h"
#include "debug.h" // is_debug, dustbunny_debug()
#include "dustbunny.h"
#include "lexer.h" // tokenise_input()
#include "nodes.h" // Node
#include "parser.h"
#include "preproc.h" // preprocess_tokens()
#include "tokens.h"  // Token
#include "variables.h"
#include "version.h" // DUSTBUNNY_VERSION_XXXXX

#include "executor.h"

// DUSTBUNNY - HOBBY LINUX SHELL
// https://github.com/dot-underscore1703/dustbunny

struct ShellState {
	char *user_input; // Read user input into this variable.

	int opt; // Store arg parsing option.

	bool interactive_input; // Are we reading user input or has our command been
	                        // passed via args?
	bool print_tokens_only; // If true, print the list of tokens instead of
	                        // parsing/executing them.
	bool print_variables_only;
};

const char *dustbunny_version_info = "Dustbunny version " DUSTBUNNY_VERSION_MAJOR
									 "." DUSTBUNNY_VERSION_MINOR "." DUSTBUNNY_VERSION_PATCH "\n"
									 "Copyright (c)     " DUSTBUNNY_RELEASE_YEAR " Rory L.\n"
									 "License           MIT\n"
									 "Compiled on       " __DATE__ " at " __TIME__ ".\n\n"
									 "You can view the Dustbunny repo at "
									 "https://github.com/dot-underscore1703/dustbunny\n";

const char *dustbunny_usage =
	"dustbunny [OPTIONS]\n\n"

	"Options:\n"
	"     -v, --version               Print version information and then "
	"exit.\n"
	"     -c, --command <COMMAND>     Execute a command from args rather than "
	"interactive input.\n"
	"     -d, --debug                 Enter debug mode and enable extreme "
	"logging (very verbose, "
	"will clutter terminal).\n"
	"     -h, --help                  Print usage information and then exit.\n"
	"     -t, --tokens                Instead of parsing and executing input, "
	"lex into tokens and "
	"print the tokens.\n"
	"     -V, --variables             Print the variables given to dustbunny "
	"after processing "
	"them.";

char *dustbunny_program_name = NULL;

/// The entry point of program. Self explainable.
int main(int argc, char **argv, char **envp) {
	struct ShellState dustbunny_state = {NULL, 0, true, false, false};

	// "Export" the program name so other functions can use it.
	dustbunny_program_name = argv[0];

	static struct option long_options[] = {
		{"version", no_argument, 0, 'v'},  {"debug", no_argument, 0, 'd'},
		{"tokens", no_argument, 0, 't'},   {"command", required_argument, 0, 'c'},
		{"help", no_argument, 0, 'h'},     {"fish", no_argument, NULL, 1000},
		{"variables", no_argument, 0, 'V'}};

	while ((dustbunny_state.opt = getopt_long(argc, argv, "Vvdtc:h", long_options, NULL)) != -1) {
		switch (dustbunny_state.opt) {
		case 'v': {
			printf("%s", dustbunny_version_info);
			exit(EXIT_SUCCESS);
			break;
		}
		case 'd': {
			is_debug = 1;
			dustbunny_debug("debug prints activated with -d");
			break;
		}
		case 't': {
			dustbunny_state.print_tokens_only = true;
			dustbunny_debug("show tokens only activated with -t");
			break;
		}
		case 'c': {
			dustbunny_state.interactive_input = false;

			if ((dustbunny_state.user_input = optarg) == NULL) {
				exit(EXIT_FAILURE);
			}

			break;
		}
		case 'h': {
			printf("%s", dustbunny_usage);
			exit(EXIT_SUCCESS);
			break;
		}
		case 'V': {
			dustbunny_state.print_variables_only = true;
			dustbunny_debug("show variables only activated with -V");
			break;
		}
		case 1000: {
			printf("ERROR: Dustbunny refuses to swim.\n");
			exit(EXIT_FAILURE);
			break;
		}
		}
	}
	// Set up the Arena Allocator for the tokens
	if (token_arena_init(64 * sizeof(Token))) {
		printf("%s: Error initiliasing token arena (FATAL)\n", dustbunny_program_name);
		return 1;
	}

	// Insert all the variables into dustbunny
	shellvar_init(envp, 128);

	for (;;) {
		if (dustbunny_state.print_variables_only == true) {
			for (size_t i = 0; envp[i] != NULL; ++i) {
				char *key = strtok(envp[i], "=");
				printf("%s=%s\n", key, shellvar_get(key));
			}
			exit(EXIT_SUCCESS);
		}

		if (dustbunny_state.interactive_input == true) {
			dustbunny_state.user_input = readline(": ");
		}

		dustbunny_debug("input: %s", dustbunny_state.user_input);
		if (dustbunny_state.user_input == NULL) {
			break;
		}

		// Clean arena before (re)use.
		token_arena_clear();

		TokenPtr *token_buffer = malloc(64 * sizeof(TokenPtr));
		tokenise_input(token_buffer, 64, dustbunny_state.user_input);

		// tokenise_input(token_buffer, 128, dustbunny_state.user_input);

		TokenPtr *processed = preprocess_tokens(token_buffer);

		parser_init(1024);

		if (dustbunny_state.print_tokens_only == true) {
			printf("BEFORE PRE-PROCESSING:\n");
			for (size_t idx = 0; token_buffer[idx].arena != NULL; ++idx) {
				char typebuf[20];
				Token *token = arena_get_ptr(token_buffer[idx]);

				if (token->type == TOKEN_TEXT) {
					printf("\t%s(%s)\n", token_type_as_str(typebuf, 20, token),
					       (char *)arena_get_ptr(token->value));
				} else {
					printf("\t%s()\n", token_type_as_str(typebuf, 20, token));
				}
			}
			printf("AFTER PRE-PROCESSING:\n");
			for (size_t idx = 0; processed[idx].arena != NULL; ++idx) {
				char typebuf[20];
				Token *token = arena_get_ptr(processed[idx]);

				if (token->type == TOKEN_TEXT) {
					printf("\t%s(%s)\n", token_type_as_str(typebuf, 20, token),
					       (char *)arena_get_ptr(token->value));
				} else {
					printf("\t%s()\n", token_type_as_str(typebuf, 20, token));
				}
			}
		}

		NodePtr ast = parse_tokens(processed);
		execute_ast(ast);

		// cleanup on exit
		free(token_buffer);
		free(processed);
		if (dustbunny_state.interactive_input == false) {
			exit(EXIT_SUCCESS);
		} else {
			free(dustbunny_state.user_input);
			dustbunny_state.user_input = NULL;
		}
	}
	token_arena_destroy();

	fprintf(stderr, "%s: goodbye!\n", dustbunny_program_name);

	exit(EXIT_SUCCESS);
	return 0;
}
