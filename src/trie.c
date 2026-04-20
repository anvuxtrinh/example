#include "trie.h"

Trie* trie_init(){
    Trie* root = calloc(1, sizeof(*root));
    return root;
}

bool trie_insert(Trie* root, const cstrv s, int data){
    assert(root != NULL);
    Trie* node = root;
    for(size_t i=0; i<s.size; i++){
        if(node->next[s.data[i]] == NULL){
            node->next[s.data[i]] = calloc(1, sizeof(*node->next[s.data[i]]));
        }
        node = node->next[s.data[i]];
    }
    node->data = data;
    return 0;
}

int trie_search(Trie* root, const cstrv s){
    assert(root != NULL);
    Trie* node = root;
    for(size_t i=0; i<s.size; i++){
        if(node->next[s.data[i]] == NULL) return 0;
        node = node->next[s.data[i]];
    }
    return node->data;
}

void trie_free(Trie* root){
    if(root == NULL) return;
    for(size_t i=0; i<128; i++){
        trie_free(root->next[i]);
    }
    free(root);
}
