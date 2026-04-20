#ifndef TRIE_STRUCTURE_HEADER
#define TRIE_STRUCTURE_HEADER

#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>

#include "cstr.h"

typedef struct Trie{
    int data;
    struct Trie* next[128];
} Trie;

Trie* trie_init();
bool trie_insert(Trie* root, const cstrv s, int data);
int trie_search(Trie* root, const cstrv s);
void trie_free(Trie* root);

#endif
