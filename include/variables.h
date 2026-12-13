#ifndef VARIABLES_H
#define VARIABLES_H

#include <stdbool.h>
#include <stddef.h>

void shellvar_init(char **envp, size_t size);
int shellvar_add(char *key, char *value, bool overwrite);
int shellvar_remove(char *key);
int shellvar_export(char *key);
char *shellvar_get(char *key);

#endif
