#ifndef SHELL_UTILITY_FUNCTION_HEADER
#define SHELL_UTILITY_FUNCTION_HEADER

#include "parser.h"

char* get_input();

void redirect_start(RedirectList* redirs);
void redirect_end(RedirectList* redirs);

#endif
