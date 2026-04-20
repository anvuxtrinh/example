#include "utils.h"

#include <unistd.h>
#include <fcntl.h>

#include <readline/readline.h>

char* get_input(){
    return readline("$ ");
}

void redirect_start(RedirectList* redirs){
    for(size_t i=0; i<redirs->size; i++){
        int oldfd;
        if(redirs->data[i].io == REDIRECT_INPUT){
            oldfd = open(redirs->data[i].file.data, O_RDONLY);
        } else {
            int flag = O_WRONLY | O_CREAT;
            if(redirs->data[i].truncated) flag |= O_TRUNC;
            else flag |= O_APPEND;
            oldfd = open(redirs->data[i].file.data, flag);
        }
        dynarr_free(&redirs->data[i].file);
        int newfd = redirs->data[i].fd;
        dup2(oldfd, newfd);
        close(oldfd);
    }
}

void redirect_end(RedirectList* redirs){
    fflush(stdout);
    fflush(stderr);
    for(size_t i=0; i<redirs->size; i++){
        close(redirs->data[i].fd);
    }
}

