// ====================================
// BUILTINS.C - DEFINE BUILTIN COMMANDS
// ====================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "dustbunny.h"
#include "variables.h"
#include "version.h"

static size_t get_argc(char **argv) {
	size_t i = 0;
	while (*argv != NULL) {
		++i;
		++*argv;
	}
	*argv -= i;
	return i;
}

/// Builtin command for printing help screen and usage, alongside other details like version,
/// license etc.
int builtins_help(char **argv) {
	if (get_argc(argv) > 1) {
		if (strcmp(argv[1], "help") == 0) {
			printf("print help and information about dustbunny or a specific command");
		} else if (strcmp(argv[1], "exit") == 0) {
			printf("exit dustbunny\n");

		} else if (strcmp(argv[1], "quit") == 0) {
			printf("exit dustbunny\n");

		} else if (strcmp(argv[1], "cd") == 0) {
			printf("change current directory\n"
			       "you may also omit the 'cd' and simply type a directory path, "
			       "dustbunny will "
			       "put you there anyways\n");

		} else if (strcmp(argv[1], "export") == 0) {
			printf("change or add an environment variable\n");
		} else if (strcmp(argv[1], "echo") == 0) {
			printf("print args\n");

		} else if (strcmp(argv[1], "pwd") == 0) {
			printf("print working directory\n");
		}
		return 0;
	}
	printf("_____█________________█___█_____________________________\n"
	       "_____█________________█___█_____________________________\n"
	       "__████__█__█___███__████__████___█__█__███___███___█__█_\n"
	       "_█___█__█__█__██______█___█___█__█__█__█__█__█__█__█__█_\n"
	       "_█___█__█__█____█_____█___█___█__█__█__█__█__█__█__█__█_\n"
	       "__████___███__████____█___████____███__█__█__█__█___███_\n"
	       "______________________________________________________█_\n"
	       "___________________________________________________█__█_\n"
	       "____________________________________________________███_\n\n"
	       "DUSTBUNNY %s.%s.%s\n"
	       "Copyright (c) %s Rory Lane, MIT\n"
	       "Compiled on %s at %s.\n\n"
	       "Built-in commands:\n\t"
	       "help <builtin>          - print help and information about dustbunny or a "
	       "specific "
	       "command\n\t"
	       "exit/quit               - exit dustbunny\n\t"
	       "<path to directory>     - change current directory (like cd)\n\t"
	       "cd <path to directory>  - change current directory (this is cd)\n\t"
	       "export                  - change or add an environment variable\n\t"
	       "echo <args>             - print args\n\t"
	       "pwd                     - print working directory\n\n"
	       "View the repo at https://github.com/dot-underscore1703/dustbunny.\n",
	       DUSTBUNNY_VERSION_MAJOR, DUSTBUNNY_VERSION_MINOR, DUSTBUNNY_VERSION_PATCH,

	       DUSTBUNNY_RELEASE_YEAR,

	       __DATE__, __TIME__);

	return 0;
}

/// Builtin command for changing of directories. The user may either simply enter a path to a
/// directory, or prefix the path with the 'cd' command.
int builtins_cd(char **argv) {
	if (strcmp(argv[0], "cd") == 0) {
		if (get_argc(argv) > 2) {
			fprintf(stderr, "%s: Too many arguments\n", dustbunny_program_name);
		} else {
			char *old_pwd = shellvar_get("PWD");

			char *path;
			if (strcmp("-", argv[1]) == 0) {
				path = shellvar_get("OLDPWD");
			} else {
				path = argv[1];
			}
			if (chdir(path) != 0) {
				perror("dustbunny: chdir");
			} else {
				if (shellvar_add("PWD", path, true)) {
					perror("dustbunny: cd:");
				}
				if (shellvar_add("OLDPWD", old_pwd, true)) {
					perror("dustbunny: cd:");
				}

				printf("%s: pwd: '%s'\n", dustbunny_program_name, argv[1]);
			}
		}
		return 0;
	}
	if (get_argc(argv) > 1) {
		fprintf(stderr, "%s: Too many arguments\n", dustbunny_program_name);
	} else {
		char *old_pwd = shellvar_get("PWD");
		if (chdir(argv[0]) != 0) {
			perror("dustbunny: chdir");
		} else {
			if (shellvar_add("PWD", argv[1], true)) {
				perror("dustbunny: cd:");
			}
			if (shellvar_add("OLD_PWD", old_pwd, true)) {
				perror("dustbunny: cd:");
			}
			printf("%s: new working dir: '%s'\n", dustbunny_program_name, argv[0]);
		}
	}
	return 0;
}

/// Builtin command for echoing (printing) strings.
int builtins_echo(char **argv) {
	while (*argv != NULL) {
		printf("%s", *argv);
		++argv;
	}
	return 0;
}

/// Builtin command for printing working directory.
int builtins_pwd() {
	char *pwd = getcwd(NULL, 32);
	if (pwd != NULL) {
		printf("%s\n", pwd);
		free(pwd);
	} else {
		perror("dustbunny");
		return 1;
	}
	return 0;
}

int builtins_export(char **argv) {
	if (get_argc(argv) > 2) {
		printf("%s: Too many arguments\n", dustbunny_program_name);
		return 1;
	}
	// use '=' because we need the character and not a string containing =
	char *equals = strchr(argv[1], '=');

	if (!equals) {
		return 1;
	}

	// if equals was found
	*equals = '\0';
	char *env_name = argv[1];
	char *env_value = equals + 1;

	shellvar_add(env_name, env_value, true);
	shellvar_export(env_name);

	return 0;
}
