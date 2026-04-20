#ifndef SHELL_COMMAND_PARSER_HEADER
#define SHELL_COMMAND_PARSER_HEADER

#include <stdio.h>

#include "dynarr.h"
#include "cstr.h"
#include "trie.h"

typedef enum RedirectIO {REDIRECT_INPUT=0, REDIRECT_OUTPUT} RedirectIO;
typedef struct Redirect{
    int fd;
    cstr file;
    RedirectIO io;
    bool truncated;
} Redirect;

typedef struct RedirectList{
    Redirect* data;
    size_t size;
    size_t capacity;
} RedirectList;

typedef struct ArgList{
    cstr* data;
    size_t size;
    size_t capacity;
} ArgList;

typedef struct Command{
    ArgList args;
    RedirectList redirs;
} Command;

typedef struct CommandList{
    Command* data;
    size_t size;
    size_t capacity;
} CommandList;

bool parse_cmds(cstr cmdline, CommandList* cmdlist);
void free_cmdlist(CommandList* cmdlist);

#endif
