#include "dynarr.h"
#define DYNARR_STRING_STRINGVIEW_IMPLEMENTATION
#include "cstr.h"
#include "parser.h"
#include "command.h"
#include "utils.h"

int main(int argc, char *argv[]) {
    setbuf(stdout, NULL);

    cmd_init();
    char* input = NULL;
    CommandList cmdlist = {0};

    while((input = get_input()) != NULL){
        cstr cstr_input = {
            .data = input,
            .size = strlen(input),
        };

        parse_cmds(cstr_input, &cmdlist);
        cmd_run(&cmdlist);
        free_cmdlist(&cmdlist);

        free(input);
    }

    dynarr_free(&cmdlist);
    return 0;
}

