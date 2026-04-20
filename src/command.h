#ifndef SHELL_COMMANDS_HEADER
#define SHELL_COMMANDS_HEADER

#include "parser.h"

enum CommandType{
    COMMAND_NOT_FOUND=0,
    COMMAND_EXIT,
    COMMAND_ECHO,
    COMMAND_TYPE,
    COMMAND_PWD,
    COMMAND_CD,
    COMMAND_EXTERNAL
};

void cmd_init();
void cmd_run(CommandList* cmdlist);

#endif
