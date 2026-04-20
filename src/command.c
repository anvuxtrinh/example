#include "command.h"

#include <stdlib.h>

#include <unistd.h>
#include <sys/wait.h>
#include <readline/readline.h>
#include <dirent.h>

#include "dynarr.h"
#include "cstr.h"
#include "trie.h"
#include "utils.h"

static Trie* commands = NULL;
static cstr executable = {0};

void cmd_complete_builtin(cstrArr* list, Trie* node, char buf[256], int d){
    if(node == NULL) return;
    for(int i=0; i<128; i++){
        if(node->next[i] == NULL) continue;
        buf[d] = i;
        if(i == 0){
            cstr str = {0};
            cstr_append(&str, buf);
            dynarr_append(&str, '\0');
            dynarr_append(list, str);
        } else cmd_complete_builtin(list, node->next[i], buf, d+1);
    }
}

void cmd_complete_external(cstrArr* list, cstrv str){
    cstr cstr_dir = {0};
    cstrv path = {getenv("PATH"), 0};
    path.size = strlen(path.data);
    while(path.size > 0){
        executable.size = 0;
        cstrv cstrv_dir = cstrv_tokenize(&path, ':');
        dynarr_copy(&cstr_dir, &cstrv_dir);
        dynarr_append(&cstr_dir, '\0');

        DIR* d = opendir(cstr_dir.data);
        struct dirent* de;
        while((de = readdir(d)) != NULL){
            if(strncmp(str.data, de->d_name, str.size) == 0){
                cstr entry = {0};
                cstr_append(&entry, de->d_name);
                dynarr_append(&entry, '\0');
                dynarr_append(list, entry);
            }
        }
        closedir(d);
    }
    dynarr_free(&cstr_dir);
}

char* cmd_complete(const char *text, int state){
    static cstrArr list = {0};
    static int index = 0;
    
    if(state == 0){
        index = 0;
        for(size_t i=0; i<list.size; i++){
            dynarr_free(&list.data[i]);
        }
        list.size = 0;

        cstrv str = {text, strlen(text)};
        char buf[256];
        int d = 0;
        Trie* node = commands;
        while(text[d] != '\0'){
            if(node->next[text[d]] == NULL) break;
            buf[d] = text[d];
            node = node->next[text[d]];
            d++;
        }

        if(d == str.size) cmd_complete_builtin(&list, node, buf, d);
        cmd_complete_external(&list, str);
    }

    if(index < list.size){
        return strdup(list.data[index++].data);
    }

    return NULL;
}

void cmd_init(){
    commands = trie_init();
    trie_insert(commands, (cstrv){"exit", 5}, COMMAND_EXIT);
    trie_insert(commands, (cstrv){"echo", 5}, COMMAND_ECHO);
    trie_insert(commands, (cstrv){"type", 5}, COMMAND_TYPE);
    trie_insert(commands, (cstrv){"pwd", 4} , COMMAND_PWD );
    trie_insert(commands, (cstrv){"cd", 3}  , COMMAND_CD  );
    rl_completion_entry_function = cmd_complete;
}

int cmd_check(cstrv cmd){
    executable.size = 0;

    int cmd_id = trie_search(commands, cmd);
    if(cmd_id != COMMAND_NOT_FOUND) return cmd_id;

    cstrv path = {getenv("PATH"), 0};
    path.size = strlen(path.data);
    while(path.size > 0){
        executable.size = 0;
        cstrv dir = cstrv_tokenize(&path, ':');
        cstr_appendv(&executable, dir);
        dynarr_append(&executable, '/');
        cstr_appendv(&executable, cmd);
        dynarr_append(&executable, '\0');

        FILE* fd = fopen(executable.data, "r");
        if(fd != NULL){
            cmd_id = COMMAND_EXTERNAL;
            fclose(fd);
            return cmd_id;
        }
    }

    return COMMAND_NOT_FOUND;
}

void cmd_exit(ArgList args){
    if(args.size > 1) exit(cstrv_int(cstr_cstrv(args.data[1])));
    exit(0);
}

void cmd_exec(cstr exe, ArgList arglist){
    pid_t pid = fork();
    if(pid == -1) fprintf(stderr, "ERROR: fork()...");
    else if(pid == 0){
        char** argv = malloc(sizeof(*argv) * (arglist.size + 1));
        for(size_t i=0; i<arglist.size; i++){
            argv[i] = arglist.data[i].data;
        }
        argv[arglist.size] = NULL;
        execv(exe.data, argv);
    } else waitpid(pid, NULL, 0);
}

void cmd_echo(ArgList args){
    for(size_t i=1; i<args.size; i++){
        if(i != 1) printf(" ");
        printf("%s", args.data[i].data);
    }
    printf("\n");
}

void cmd_type(ArgList args){
    for(size_t i=1; i<args.size; i++){
        cstrv arg = cstr_cstrv(args.data[i]);
        switch(cmd_check(arg)){
            case COMMAND_NOT_FOUND: 
                printf("%s: not found\n", arg.data);
                break;
            case COMMAND_EXTERNAL: 
                printf("%s is %s\n", arg.data, executable.data);
                break;
            default:
                printf("%s is a shell builtin\n", arg.data);
                break;
        }
    }
}

void cmd_pwd(){
    char buf[512] = {0};
    getcwd(buf, 512);
    printf("%s\n", buf);
}

void cmd_cd(ArgList arglist){
    cstrv arg = cstr_cstrv(arglist.data[1]);
    cstr dir = {0};
    if(arg.size == 0 || arg.data[0] == '~'){
        cstr_append(&dir, getenv("HOME"));
        if(arg.size > 0 && arg.data[0] == '~'){
            cstr_appendv(&dir, (cstrv){arg.data+1, arg.size-1});
        }
    } else cstr_appendv(&dir, arg);
    dynarr_append(&dir, '\0');

    if(chdir(dir.data) != 0){
        printf("cd: %s: No such file or directory\n", dir.data);
    }
    dynarr_free(&dir);
}

void cmd_run_args(ArgList args){
    if(args.size == 0) return;
    cstrv cmd = cstr_cstrv(args.data[0]);

    int cmd_id = cmd_check(cmd);
    if(cmd_id == COMMAND_EXIT) cmd_exit(args);
    else if(cmd_id == COMMAND_EXTERNAL){
        cmd_exec(executable, args);
    } else if(cmd_id == COMMAND_ECHO){
        cmd_echo(args);
    } else if(cmd_id == COMMAND_TYPE){
        cmd_type(args);
    } else if(cmd_id == COMMAND_PWD){
        cmd_pwd();
    } else if(cmd_id == COMMAND_CD){
        cmd_cd(args);
    } else if(cmd_id == COMMAND_NOT_FOUND){
        printf("%.*s: command not found\n", (int)cmd.size, cmd.data);
    }
}

void cmd_run_helper(CommandList* cmdlist, int index){
    ArgList args = cmdlist->data[index].args;
    RedirectList redirs = cmdlist->data[index].redirs;
    redirect_start(&redirs);

    if(index + 1 < cmdlist->size){
        int pfd[2];
        if(pipe(pfd) == -1) perror("ERROR: pipe(): ");

        pid_t pid = fork();
        if(pid == -1) fprintf(stderr, "ERROR: fork()...");
        else if(pid == 0){
            close(pfd[0]);
            dup2(pfd[1], fileno(stdout));
            cmd_run_args(args);
            close(pfd[1]);
            exit(0);
        } else {
            close(pfd[1]);
            dup2(pfd[0], fileno(stdin));
            cmd_run_helper(cmdlist, index+1);
            close(pfd[0]);
            waitpid(pid, NULL, 0);
        }
    } else cmd_run_args(args);

    redirect_end(&redirs);
}

void cmd_run(CommandList* cmdlist){
    int stdinfd = dup(fileno(stdin));
    int stdoutfd = dup(fileno(stdout));
    int stderrfd = dup(fileno(stderr));
    
    if(cmdlist->size > 0) cmd_run_helper(cmdlist, 0);

    dup2(stdinfd, fileno(stdin));
    dup2(stdoutfd, fileno(stdout));
    dup2(stderrfd, fileno(stderr));
    close(stdinfd);
    close(stdoutfd);
    close(stderrfd);
}
