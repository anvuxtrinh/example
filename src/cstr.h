#ifndef DYNARR_STRING_STRINGVIEW_HEADER
#define DYNARR_STRING_STRINGVIEW_HEADER

#include <string.h>

#include "dynarr.h"

// Use the following line before #include for implementation
// #define DYNARR_STRING_STRINGVIEW_IMPLEMENTATION

// Not '\0' Terminated!
// Be sure to put '\0' to work with string.h!
typedef struct cstr{
    char* data;
    size_t size;
    size_t capacity;
} cstr;

typedef struct cstrv{
    const char* data;
    size_t size;
} cstrv;

typedef struct cstrArr{
    cstr* data;
    size_t size;
    size_t capacity;
} cstrArr;

typedef struct cstrvArr{
    cstrv* data;
    size_t size;
    size_t capacity;
} cstrvArr;

void cstr_append(cstr* str, const char* s);
void cstr_appendv(cstr* str, cstrv s);

void cstr_replace(cstr* str, char oldchar, char newchar);

cstrv cstr_cstrv(cstr str);
cstr cstrv_cstr(cstrv str);

cstrv cstrv_tokenize(cstrv* str, char delim);
cstrvArr cstrv_split(cstrv str, char delim);

int cstrv_int(cstrv str);

#ifdef DYNARR_STRING_STRINGVIEW_IMPLEMENTATION

void cstr_append(cstr* str, const char* s){
    size_t len = strlen(s);
    dynarr_appendn(str, s, len);
}

void cstr_appendv(cstr* str, cstrv s){
    dynarr_appendn(str, s.data, s.size);
}

void cstr_replace(cstr* str, char oldchar, char newchar){
    for(size_t i=0; i<str->size; i++){
        if(str->data[i] == oldchar) str->data[i] = newchar;
    }
}

cstrv cstr_cstrv(cstr str){
    return (cstrv){str.data, str.size};
}

cstr cstrv_cstr(cstrv str){
    cstr s = {0};
    cstr_appendv(&s, str);
    return s;
}

cstrv cstrv_tokenize(cstrv* str, char delim){
	size_t i = 0;
	while(i < str->size && str->data[i] != delim) i++;
	cstrv token = {str->data, i};
	while(i < str->size && str->data[i] == delim) i++;
	str->data += i;
	str->size -= i;
	return token;
}

cstrvArr cstrv_split(cstrv str, char delim){
    cstrvArr list = {0};
    while(str.size > 0){
        cstrv token = cstrv_tokenize(&str, delim);
        dynarr_append(&list, token);
    }
    return list;
}

int cstrv_int(cstrv str){
    int n = 0;
    for(size_t i=0; i<str.size; i++){
        char c = str.data[i];
        if(c < '0' || c > '9') break;
        n = n*10 + c-'0';
    }
    return n;
}

#undef DYNARR_STRING_STRINGVIEW_IMPLEMENTATION
#endif

#endif
