#ifndef DUSTBUNNY_H
#define DUSTBUNNY_H

// If someone renames the dustbunny binary to say, 'db', they set argv0 to 'db' when they run
// dustbunny. This string holds the program name in argv0, so debug prints will print what the user
// wants it to.
extern char *dustbunny_program_name;

#endif
