#include "parser.h"

typedef enum ScannerState{
    STATE_NONE=0,
    STATE_SINGLEQUOTE,
    STATE_DOUBLEQUOTE,
    STATE_NUMBER,
} ScannerState;

typedef enum TokenType{
    TOKEN_STR,
    TOKEN_REDIRECT_FD,
    TOKEN_REDIRECT_INPUT,
    TOKEN_REDIRECT_OUTPUT,
    TOKEN_REDIRECT_OUTPUT_APPEND,
    TOKEN_PIPE,
} TokenType;

typedef struct Token{
    TokenType type;
    cstr str;
} Token;

typedef struct TokenList{
    Token* data;
    size_t size;
    size_t capacity;
} TokenList;

typedef struct Scanner{
    ScannerState state;
    cstr str;
    size_t i;
    Token token;
    TokenList tokens;
} Scanner;

bool scanner_end(Scanner* scanner){
    return scanner->i >= scanner->str.size;
}

char scanner_next(Scanner* scanner){
    if(scanner_end(scanner)) return '\0';
    return scanner->str.data[scanner->i++];
}

void scanner_back(Scanner* scanner){
    scanner->i = scanner->i > 0 ? scanner->i-1 : 0;
}

void scanner_make_token(Scanner* scanner, TokenType type){
    scanner->token.type = type;
    if(type != TOKEN_STR || scanner->token.str.size > 0){
        dynarr_append(&scanner->token.str, '\0');
        dynarr_append(&scanner->tokens, scanner->token);
        scanner->token = (Token){0};
    }
}

void parse_none(Scanner* scanner){
    char c = scanner_next(scanner), n = 0;
    if('0' <= c && c <= '9'){
        if(scanner->token.str.size == 0){
            scanner->state = STATE_NUMBER;
        }
        dynarr_append(&scanner->token.str, c);
        return;
    }
    switch(c){
        case '\'':
            scanner->state = STATE_SINGLEQUOTE;
            break;
        case '"':
            scanner->state = STATE_DOUBLEQUOTE;
            break;
        case '\\':
            n = scanner_next(scanner);
            dynarr_append(&scanner->token.str, n);
            break;
        case '<':
            scanner_make_token(scanner, TOKEN_STR);
            scanner_make_token(scanner, TOKEN_REDIRECT_INPUT);
            break;
        case '>':
            scanner_make_token(scanner, TOKEN_STR);
            n = scanner_next(scanner);
            if(n == '>') scanner_make_token(scanner, TOKEN_REDIRECT_OUTPUT_APPEND);
            else {
                scanner_back(scanner);
                scanner_make_token(scanner, TOKEN_REDIRECT_OUTPUT);
            }
            break;
        case '|':
            scanner_make_token(scanner, TOKEN_STR);
            scanner_make_token(scanner, TOKEN_PIPE);
            break;
        case ' ':
            scanner_make_token(scanner, TOKEN_STR);
            break;
        default:
            dynarr_append(&scanner->token.str, c);
            break;
    }
}

void parse_singlequote(Scanner* scanner){
    while(!scanner_end(scanner)){
        char c = scanner_next(scanner);
        if(c == '\''){
            scanner->state = STATE_NONE;
            return;
        }
        dynarr_append(&scanner->token.str, c);
    }
}

void parse_doublequote(Scanner* scanner){
    while(!scanner_end(scanner)){
        char c = scanner_next(scanner);
        if(c == '"'){
            scanner->state = STATE_NONE;
            return;
        }
        if(c == '\\'){
            char n = scanner_next(scanner);
            switch(n){
                case '$':
                case '`':
                case '\n':
                case '"':
                case '\\':
                    dynarr_append(&scanner->token.str, n);
                    break;
                default:
                    dynarr_append(&scanner->token.str, c);
                    scanner_back(scanner);
                    break;
            }
        } else dynarr_append(&scanner->token.str, c);
    }
}

void parse_number(Scanner* scanner){
    while(!scanner_end(scanner)){
        char c = scanner_next(scanner);
        if('0' <= c && c <= '9'){
            dynarr_append(&scanner->token.str, c);
        } else {
            if(c == '<' || c == '>'){
                scanner_make_token(scanner, TOKEN_REDIRECT_FD);
            }
            scanner->state = STATE_NONE;
            scanner_back(scanner);
            break;
        }
    }
}

bool parse_cmds(cstr cmdline, CommandList* cmdlist){
    Scanner scanner = {.str=cmdline};

    while(!scanner_end(&scanner)){
        switch(scanner.state){
            case STATE_NONE:
                parse_none(&scanner);
                break;
            case STATE_SINGLEQUOTE:
                parse_singlequote(&scanner);
                break;
            case STATE_DOUBLEQUOTE:
                parse_doublequote(&scanner);
                break;
            case STATE_NUMBER:
                parse_number(&scanner);
            default:
                break;
        }
    }
    scanner_make_token(&scanner, TOKEN_STR);

    Command cmd = {0};
    for(size_t i=0; i<scanner.tokens.size; i++){
        Token token = scanner.tokens.data[i];

        if(token.type == TOKEN_STR){
            cstr arg = {0};
            dynarr_copy(&arg, &token.str);
            dynarr_append(&cmd.args, arg);
        } else if(token.type == TOKEN_REDIRECT_INPUT){
            if(i+1 >= scanner.tokens.size || scanner.tokens.data[i+1].type != TOKEN_STR){
                fprintf(stderr, "Error: expected a filename for redirection\n");
            } else {
                int fd = 0;
                if(i > 0 && scanner.tokens.data[i-1].type == TOKEN_REDIRECT_FD){
                    fd = cstrv_int(cstr_cstrv(scanner.tokens.data[i-1].str));
                }
                Redirect redir = {
                    .fd = fd,
                    .io = REDIRECT_INPUT,
                };
                dynarr_copy(&redir.file, &scanner.tokens.data[i+1].str);
                dynarr_append(&cmd.redirs, redir);
                i++;
            }
        } else if(token.type == TOKEN_REDIRECT_OUTPUT || token.type == TOKEN_REDIRECT_OUTPUT_APPEND){
            if(i+1 >= scanner.tokens.size || scanner.tokens.data[i+1].type != TOKEN_STR){
                fprintf(stderr, "Error: expected a filename for redirection\n");
            } else {
                int fd = 1;
                if(i > 0 && scanner.tokens.data[i-1].type == TOKEN_REDIRECT_FD){
                    fd = cstrv_int(cstr_cstrv(scanner.tokens.data[i-1].str));
                }
                Redirect redir = {
                    .fd = fd,
                    .io = REDIRECT_OUTPUT,
                    .truncated = token.type == TOKEN_REDIRECT_OUTPUT,
                };
                dynarr_copy(&redir.file, &scanner.tokens.data[i+1].str);
                
                
                (&cmd.redirs, redir);
                i++;
            }
        } else if(token.type == TOKEN_PIPE){
            dynarr_append(cmdlist, cmd);
            cmd = (Command){0};
        }
    }
    dynarr_append(cmdlist, cmd);
}

void free_arglist(ArgList* args){
    for(size_t i=0; i<args->size; i++){
        dynarr_free(&args->data[i]);
    }
    dynarr_free(args);
}

void free_redirectlist(RedirectList* redirs){
    for(size_t i=0; i<redirs->size; i++){
        dynarr_free(&redirs->data[i].file);
    }
    dynarr_free(redirs);
}

void free_cmdlist(CommandList* cmdlist){
    for(size_t i=0; i<cmdlist->size; i++){
        free_arglist(&cmdlist->data[i].args);
        free_redirectlist(&cmdlist->data[i].redirs);
    }
    cmdlist->size = 0;
}

