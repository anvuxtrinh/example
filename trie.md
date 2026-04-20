# Trie Data Structure & Application to Your Project

## Table of Contents

1. [Introduction](#introduction)
2. [What is a Trie?](#what-is-a-trie)
3. [How Trie Works](#how-trie-works)
4. [Trie in Your Project](#trie-in-your-project)
5. [Implementation Details](#implementation-details)
6. [Complexity Analysis](#complexity-analysis)
7. [Advantages & Disadvantages](#advantages--disadvantages)
8. [Advanced Features](#advanced-features)
9. [Testing & Debugging](#testing--debugging)

---

## Introduction

A **Trie** (pronounced "try", from "re**trie**val") is a specialized tree-based data structure designed for efficient **prefix-based string searching and storage**. In your CLI calculator project, the Trie serves as the **command registry** that maps command names to their handler functions.

### Why Trie for Your Project?

Your project needs:
- ✅ Fast command lookup by name
- ✅ No hash collisions
- ✅ Predictable performance
- ✅ Support for autocomplete (future enhancement)
- ✅ Clean, understandable code structure

**Trie delivers all of these!**

---

## What is a Trie?

### **Definition**

A **Trie** is an $m$-ary tree where:
- Each node represents a character
- Paths from root to node represent prefixes/words
- Each node can have up to **ALPHABET_SIZE** children (256 for ASCII)
- Leaf nodes (or specially marked nodes) represent complete words

### **Etymology**

```
"Trie" comes from "reTRIEval"
Not pronounced "tree" (though it is a tree structure)
```

### **Visual Analogy**

Think of it like a **file directory system**:
```
/
├─ a/
│  └─ d/
│     └─ d/      ← "add" is here
├─ d/
│  ├─ i/
│  │  └─ v/
│  │     └─ i/
│  │        └─ d/
│  │           └─ e/  ← "divide" is here
├─ h/
│  ├─ e/
│  │  └─ l/
│  │     └─ p/   ← "help" is here
└─ s/
   └─ u/
      └─ b/
         └─ (and so on)
```

Each path from root represents a command!

---

## How Trie Works

### **Core Concept: Character-by-Character Path**

```
To find "add":
┌─────────────────────────────────────────┐
│ Start at root                           │
└────────────┬────────────────────────────┘
             │
             ▼
┌─────────────────────────────────────────┐
│ Read character 'a'                      │
│ Follow root.children['a']               │
└────────────┬────────────────────────────┘
             │
             ▼
┌─────────────────────────────────────────┐
│ Read character 'd'                      │
│ Follow node_a.children['d']             │
└────────────┬────────────────────────────┘
             │
             ▼
┌─────────────────────────────────────────┐
│ Read character 'd'                      │
│ Follow node_ad.children['d']            │
└────────────┬────────────────────────────┘
             │
             ▼
┌─────────────────────────────────────────┐
│ End of string                           │
│ Check if current node is marked         │
│ as command endpoint ✓                   │
└─────────────────────────────────────────┘
```

### **Node Structure**

```c
typedef struct TrieNode {
    // Array of pointers to child nodes
    // One entry for each possible character
    struct TrieNode* children[256];
    
    // Function pointer to command handler
    // NULL if this is not a command endpoint
    CommandHandler handler;
    
    // Flag indicating if this node marks
    // the end of a valid command
    int is_command;
    
    // Optional: store command name for help/debugging
    char* command_name;
} TrieNode;
```

**Memory Layout**:
```
TrieNode {
    children[256]:     256 × 8 bytes = 2,048 bytes (64-bit pointers)
    handler:           1 × 8 bytes   = 8 bytes
    is_command:        1 × 4 bytes   = 4 bytes
    command_name:      1 × 8 bytes   = 8 bytes
    ─────────────────────────────────
    Total:                           ≈ 2,068 bytes per node
}
```

---

## Trie in Your Project

### **1. Registration Phase (Initialization)**

**Location**: `main.c` - `main()` function

When your CLI application starts, it registers all commands in the Trie:

```c
int main(void) {
    // Create empty Trie
    TrieNode* registry = trie_create();
    
    // Register command 1
    trie_insert(registry, "add", handle_add);
    // ├─ Create path: root → 'a' → 'd' → 'd'
    // └─ Mark node as command with handler
    
    // Register command 2
    trie_insert(registry, "subtract", handle_subtract);
    // ├─ Create path: root → 's' → 'u' → 'b' → 't' → 'r' → 'a' → 'c' → 't'
    // └─ Mark node as command with handler
    
    // Register more commands...
    trie_insert(registry, "multiply", handle_multiply);
    trie_insert(registry, "divide", handle_divide);
    trie_insert(registry, "help", handle_help);
    trie_insert(registry, "exit", handle_exit);
    
    // Start REPL loop
    while (1) {
        printf("> ");
        fflush(stdout);
        
        char input[256];
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        // Parse and process command
        process_command(registry, input);
    }
    
    // Cleanup
    trie_free(registry);
    return 0;
}
```

### **2. Insert Operation: Building the Trie**

**Function**: `trie_insert()` in `trie.c`

```c
void trie_insert(TrieNode* root, const char* command, 
                 CommandHandler handler) {
    if (root == NULL || command == NULL || handler == NULL) {
        return;  // Error handling
    }
    
    TrieNode* current = root;
    
    // Step 1: Traverse/create path for each character
    for (size_t i = 0; command[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)command[i];
        
        // If child doesn't exist, create it
        if (current->children[ch] == NULL) {
            current->children[ch] = trie_node_create();
            // Allocate new TrieNode with all children = NULL
        }
        
        // Move to next node
        current = current->children[ch];
    }
    
    // Step 2: Mark as command endpoint
    current->is_command = 1;
    current->handler = handler;
    current->command_name = cstr_copy(command, cstr_len(command));
}
```

**Detailed Walkthrough for "add"**:

```
Call: trie_insert(root, "add", &handle_add)

┌─────────────────────────────────────────────────┐
│ ITERATION 1: ch = 'a' (ASCII 97)               │
├─────────────────────────────────────────────────┤
│ current = root                                  │
│ root->children[97] == NULL?                     │
│ ├─ YES → Create new TrieNode                   │
│ └─ root->children[97] = new TrieNode()         │
│ current = root->children[97]  (node_a)         │
└─────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────┐
│ ITERATION 2: ch = 'd' (ASCII 100)              │
├─────────────────────────────────────────────────┤
│ current = node_a                                │
│ node_a->children[100] == NULL?                  │
│ ├─ YES → Create new TrieNode                   │
│ └─ node_a->children[100] = new TrieNode()      │
│ current = node_a->children[100]  (node_ad)     │
└─────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────┐
│ ITERATION 3: ch = 'd' (ASCII 100)              │
├─────────────────────────────────────────────────┤
│ current = node_ad                               │
│ node_ad->children[100] == NULL?                 │
│ ├─ YES → Create new TrieNode                   │
│ └─ node_ad->children[100] = new TrieNode()     │
│ current = node_ad->children[100]  (node_add)   │
└─────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────┐
│ AFTER LOOP: Mark as command                    │
├─────────────────────────────────────────────────┤
│ current = node_add                              │
│ current->is_command = 1                         │
│ current->handler = &handle_add                  │
│ current->command_name = "add"                   │
└─────────────────────────────────────────────────┘

Result: Command "add" registered! ✓
```

**Memory Allocation Timeline**:

```
Before insert:  root (256 children, all NULL)

Step 1:         root->children['a'] = new TrieNode (1 node allocated)
Step 2:         node_a->children['d'] = new TrieNode (2 nodes allocated)
Step 3:         node_ad->children['d'] = new TrieNode (3 nodes allocated)
Mark:           node_add->is_command = 1

Total: 3 new TrieNodes created
```

### **3. Search Operation: Looking Up Commands**

**Function**: `trie_search()` in `trie.c`

```c
CommandHandler trie_search(TrieNode* root, const char* command) {
    if (root == NULL || command == NULL) {
        return NULL;
    }
    
    TrieNode* current = root;
    
    // Step 1: Traverse the path
    for (size_t i = 0; command[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)command[i];
        
        // If any character's path doesn't exist, command not found
        if (current->children[ch] == NULL) {
            return NULL;
        }
        
        // Move to next node
        current = current->children[ch];
    }
    
    // Step 2: Check if this is a valid command endpoint
    if (current->is_command == 1) {
        return current->handler;
    }
    
    // Path exists but not a complete command
    return NULL;
}
```

**Example: User types "add"**

```
User Input: "add"
            ↓
Parser: command = "add"
            ↓
trie_search(registry, "add")

┌──────────────────────────────────────┐
│ ITERATION 1: ch = 'a'                │
├──────────────────────────────────────┤
│ current = root                        │
│ root->children['a'] == NULL?          │
│ ├─ NO, exists ✓                      │
│ └─ current = root->children['a']     │
└──────────────────────────────────────┘
                ↓
┌──────────────────────────────────────┐
│ ITERATION 2: ch = 'd'                │
├──────────────────────────────────────┤
│ current = node_a                      │
│ node_a->children['d'] == NULL?        │
│ ├─ NO, exists ✓                      │
│ └─ current = node_a->children['d']   │
└──────────────────────────────────────┘
                ↓
┌──────────────────────────────────────┐
│ ITERATION 3: ch = 'd'                │
├──────────────────────────────────────┤
│ current = node_ad                     │
│ node_ad->children['d'] == NULL?       │
│ ├─ NO, exists ✓                      │
│ └─ current = node_ad->children['d']  │
└──────────────────────────────────────┘
                ↓
┌──────────────────────────────────────┐
│ END OF STRING: Check if valid command│
├──────────────────────────────────────┤
│ current = node_add                    │
│ current->is_command == 1?             │
│ ├─ YES ✓                             │
│ └─ Return: current->handler          │
│    = &handle_add                     │
└──────────────────────────────────────┘

Result: handler = &handle_add ✓
Next: dispatcher calls handler(args, argc)
```

**Example: User types "ad" (incomplete)**

```
User Input: "ad"
            ↓
trie_search(registry, "ad")

Iteration 1: ch = 'a'
├─ root->children['a'] exists ✓
└─ current = node_a

Iteration 2: ch = 'd'
├─ node_a->children['d'] exists ✓
└─ current = node_ad

End of string:
├─ current = node_ad
├─ node_ad->is_command == 1?
└─ NO (is_command == 0)

Result: return NULL ✗
Output: "Error: Unknown command 'ad'"
```

**Example: User types "foo" (nonexistent)**

```
User Input: "foo"
            ↓
trie_search(registry, "foo")

Iteration 1: ch = 'f'
├─ root->children['f'] == NULL?
├─ YES ✗
└─ return NULL immediately

Result: return NULL ✗
Output: "Error: Unknown command 'foo'"
```

### **4. Complete Execution Flow in Your Project**

```
┌──────────────────────────────────────────────────────┐
│ APPLICATION START                                    │
└─────────────────┬──────────────────────────────────┘
                  │
                  ▼
        ┌─────────────────────────┐
        │ main() initializes      │
        │ registry = trie_create()│
        └────────┬────────────────┘
                 │
                 ▼
        ┌─────────────────────────────────────────┐
        │ Register all commands (INSERT phase)    │
        │ ├─ trie_insert(reg, "add", ...)        │
        │ ├─ trie_insert(reg, "divide", ...)     │
        │ ├─ trie_insert(reg, "help", ...)       │
        │ └─ ... (and more)                      │
        │                                         │
        │ Result: Populated Trie registry        │
        └────────┬────────────────────────────────┘
                 │
                 ▼
        ┌────────────────────────────────────┐
        │ REPL Loop (repeat for each command)│
        │ 1. Show prompt "> "                │
        │ 2. Read user input                 │
        │ 3. Call process_command()          │
        └────────┬────────────────────────────┘
                 │
                 ▼
        ┌──────────────────────────────────────┐
        │ parser_parse() - Parse input        │
        │ Input: "add 5 10\n"                 │
        │ Output: cmd="add", args=["5","10"] │
        └────────┬─────────────────────────────┘
                 │
                 ▼
        ┌───────────────────────────────────────────┐
        │ trie_search() - Lookup in Trie (SEARCH)  │
        │ Look for: "add"                         │
        │ Traverse: root → 'a' → 'd' → 'd'        │
        │ Return: &handle_add                     │
        └────────┬──────────────────────────────────┘
                 │
                 ▼
        ┌──────────────────────────────────────┐
        │ dispatch_command()                   │
        │ Call: handle_add(["5", "10"], 2)    │
        └────────┬─────────────────────────────┘
                 │
                 ▼
        ┌──────────────────────────────────────┐
        │ handle_add() executes                │
        │ ├─ Parse arguments                   │
        │ ├─ Calculate: 5 + 10 = 15           │
        │ └─ Output: "Result: 15"             │
        └────────┬─────────────────────────────┘
                 │
                 ▼
        ┌──────────────────────────────────────┐
        │ Cleanup & return to REPL             │
        │ Free temporary allocations           │
        └────────┬─────────────────────────────┘
                 │
                 ▼
        ┌──────────────────────────────────────┐
        │ Back to "Show prompt" (loop)        │
        └──────────────────────────────────────┘
```

---

## Implementation Details

### **Creating a Trie Node**

```c
TrieNode* trie_node_create(void) {
    // Allocate memory for new node
    TrieNode* node = (TrieNode*)malloc(sizeof(TrieNode));
    
    if (node == NULL) {
        perror("malloc failed");
        return NULL;
    }
    
    // Initialize all children to NULL
    for (int i = 0; i < 256; i++) {
        node->children[i] = NULL;
    }
    
    // Initialize other fields
    node->handler = NULL;
    node->is_command = 0;
    node->command_name = NULL;
    
    return node;
}
```

**Memory Diagram**:
```
Allocated:
┌─────────────────────────────┐
│      TrieNode               │
├─────────────────────────────┤
│ children[0]  : NULL         │
│ children[1]  : NULL         │
│ ...                         │
│ children[97] : NULL ('a')   │
│ ...                         │
│ children[255]: NULL         │
├─────────────────────────────┤
│ handler      : NULL         │
│ is_command   : 0            │
│ command_name : NULL         │
└─────────────────────────────┘
```

### **Creating Empty Trie**

```c
TrieNode* trie_create(void) {
    // Simply create root node
    return trie_node_create();
}
```

### **Freeing the Trie (Cleanup)**

```c
void trie_free(TrieNode* root) {
    if (root == NULL) {
        return;
    }
    
    // Recursively free all children
    for (int i = 0; i < 256; i++) {
        if (root->children[i] != NULL) {
            trie_free(root->children[i]);  // DFS traversal
        }
    }
    
    // Free command name string if allocated
    if (root->command_name != NULL) {
        free(root->command_name);
    }
    
    // Free the node itself
    free(root);
}
```

**Traversal Order** (Depth-First):
```
        root
       /  |  \
      a   d   h
      |   |   |
      d   i   e
      |   |   |
      d   v   l
      |   |   |
     [✓]  i   p
          |   |
          d  [✓]
          |
         [✓]

Deletion order (post-order): leaf nodes first
Step 1: Delete node_d's right child
Step 2: Delete node_d
Step 3: Delete node_div
... and so on
```

### **Helper: Delete Single Command**

```c
void trie_delete(TrieNode* root, const char* command) {
    if (root == NULL || command == NULL) {
        return;
    }
    
    TrieNode* current = root;
    
    // Find the node
    for (size_t i = 0; command[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)command[i];
        
        if (current->children[ch] == NULL) {
            return;  // Command not found
        }
        current = current->children[ch];
    }
    
    // If it's a command, unmark it
    if (current->is_command) {
        current->is_command = 0;
        current->handler = NULL;
        
        if (current->command_name != NULL) {
            free(current->command_name);
            current->command_name = NULL;
        }
    }
    
    // Note: We don't recursively delete parent nodes
    // because they might be part of other commands
    // Example: deleting "add" shouldn't affect "adds"
}
```

---

## Complexity Analysis

### **Time Complexity**

| Operation | Complexity | Explanation |
|-----------|-----------|-------------|
| **Insert** | $O(k)$ | $k$ = command length, traverse once |
| **Search** | $O(k)$ | $k$ = command length, traverse once |
| **Delete** | $O(k)$ | Mark as non-command, traverse once |
| **Total Initialization** | $O(n \cdot k)$ | $n$ commands, avg length $k$ |

Where:
- $k$ = average command length
- $n$ = number of commands

**For Your Project**:
```
Commands: "add" (3), "subtract" (8), "multiply" (8), 
          "divide" (6), "help" (4), "exit" (4)

Average command length: (3+8+8+6+4+4)/6 ≈ 5.5 characters

Lookup time for any command: O(5.5) ≈ 6 operations
This is EXTREMELY fast! (microseconds)
```

### **Space Complexity**

| Component | Space | Calculation |
|-----------|-------|------------|
| **Root node** | 2,068 bytes | 256 pointers + metadata |
| **Per command** | $O(k)$ nodes | $k$ = command length |
| **Per node** | 2,068 bytes | Fixed structure size |
| **Total for registry** | $O(n \cdot k)$ | n commands, avg length k |

**For Your Project**:
```
Assuming 10 built-in commands with avg length 6:

Root:                    1 × 2,068 bytes = 2,068 bytes
Nodes for commands:      ~60 nodes × 2,068 = ~124,080 bytes
Other metadata:                            ~5,000 bytes
                                          ───────────
Total Approximate:                        ~131 KB

This is VERY memory-efficient!
```

### **Comparison: Trie vs Alternatives**

```
For looking up "subtract" among 10 commands:

┌────────────────┬──────────┬─────────────┐
│ Data Structure │ Avg Time │ Worst Time  │
├────────────────┼──────────┼─────────────┤
│ Trie           │ O(8)     │ O(8)        │
│ Hash Table     │ O(1)     │ O(n)        │
│ BST            │ O(log n) │ O(n)        │
│ Linear Search  │ O(n×k)   │ O(n×k)      │
└────────────────┴──────────┴─────────────┘

Trie = Predictable, no worst-case degradation
```

---

## Advantages & Disadvantages

### **Advantages** ✅

| Advantage | Benefit |
|-----------|---------|
| **Predictable O(k)** | Same time regardless of command count |
| **No Collisions** | Unlike hash tables, guaranteed unique paths |
| **Prefix Support** | Natural foundation for autocomplete |
| **Sorted Order** | Alphabetical traversal possible |
| **Space Efficient** | Shared prefixes reduce memory |
| **Thread-Safe** | Read-only after initialization |
| **Clear Code** | Intuitive structure matching domain |
| **Deterministic** | No random hashing algorithms |

### **Disadvantages** ❌

| Disadvantage | Impact | Severity |
|---|---|---|
| **Higher Memory per Node** | 2,068 bytes/node vs hash pointer | Low (OK for CLIs) |
| **Pointer Chasing** | Cache misses on modern CPUs | Low (still fast) |
| **Complex Deletion** | Need careful handling of shared nodes | Low (rarely needed) |
| **Not for Key-Value Pairs** | Only works for string keys | Medium (N/A for registry) |

**Verdict for Your Project**: ✅ **All advantages, minimal disadvantages**

---

## Advanced Features

### **1. Prefix Matching (Autocomplete)**

```c
// Find all commands starting with prefix
void collect_commands(TrieNode* node, const char* prefix,
                     DynArr* results, char* buffer, int depth) {
    if (node == NULL) {
        return;
    }
    
    // If this is a command endpoint, add to results
    if (node->is_command) {
        buffer[depth] = '\0';
        dynarr_push(results, cstr_copy(buffer, depth));
    }
    
    // Recursively traverse children
    for (int i = 0; i < 256; i++) {
        if (node->children[i] != NULL) {
            buffer[depth] = (char)i;
            collect_commands(node->children[i], prefix, 
                           results, buffer, depth + 1);
        }
    }
}

DynArr* autocomplete(TrieNode* root, const char* prefix) {
    DynArr* results = dynarr_create(10);
    
    // Find node for prefix
    TrieNode* current = root;
    char buffer[64];
    int prefix_len = cstr_len(prefix);
    cstr_copy(buffer, prefix, prefix_len);
    
    for (int i = 0; i < prefix_len; i++) {
        unsigned char ch = (unsigned char)prefix[i];
        if (current->children[ch] == NULL) {
            return results;  // No matches
        }
        current = current->children[ch];
    }
    
    // Collect all commands starting with prefix
    collect_commands(current, prefix, results, buffer, prefix_len);
    return results;
}
```

**Example Usage**:
```c
// User types "su" and presses TAB
DynArr* suggestions = autocomplete(registry, "su");
// Results: ["subtract"]

// User types "h" and presses TAB
suggestions = autocomplete(registry, "h");
// Results: ["help"]

// User types "d" and presses TAB
suggestions = autocomplete(registry, "d");
// Results: ["divide"]
```

### **2. Command Count**

```c
int trie_count_commands(TrieNode* root) {
    if (root == NULL) {
        return 0;
    }
    
    int count = 0;
    
    // Count this node if it's a command
    if (root->is_command) {
        count = 1;
    }
    
    // Recursively count children
    for (int i = 0; i < 256; i++) {
        if (root->children[i] != NULL) {
            count += trie_count_commands(root->children[i]);
        }
    }
    
    return count;
}

// Usage
int total_commands = trie_count_commands(registry);
printf("Total commands: %d\n", total_commands);
```

### **3. List All Commands**

```c
void trie_list_all(TrieNode* root, char* buffer, int depth) {
    if (root == NULL) {
        return;
    }
    
    // Print if this is a command
    if (root->is_command) {
        buffer[depth] = '\0';
        printf("  - %s\n", buffer);
    }
    
    // Traverse all children
    for (int i = 0; i < 256; i++) {
        if (root->children[i] != NULL) {
            buffer[depth] = (char)i;
            trie_list_all(root->children[i], buffer, depth + 1);
        }
    }
}

// Usage
void print_all_commands(TrieNode* registry) {
    printf("Available commands:\n");
    char buffer[256];
    trie_list_all(registry, buffer, 0);
}
```

---

## Testing & Debugging

### **Test Cases**

```c
#include <stdio.h>
#include <assert.h>

void test_trie(void) {
    printf("Testing Trie Implementation...\n\n");
    
    // Test 1: Create and insert
    printf("Test 1: Create and insert commands\n");
    TrieNode* root = trie_create();
    assert(root != NULL);
    
    trie_insert(root, "add", handle_add);
    trie_insert(root, "subtract", handle_subtract);
    printf("✓ Inserted commands\n\n");
    
    // Test 2: Search for existing commands
    printf("Test 2: Search for existing commands\n");
    CommandHandler h1 = trie_search(root, "add");
    assert(h1 == handle_add);
    printf("✓ Found 'add'\n");
    
    CommandHandler h2 = trie_search(root, "subtract");
    assert(h2 == handle_subtract);
    printf("✓ Found 'subtract'\n\n");
    
    // Test 3: Search for non-existing command
    printf("Test 3: Search for non-existing command\n");
    CommandHandler h3 = trie_search(root, "foo");
    assert(h3 == NULL);
    printf("✓ 'foo' not found (correct)\n\n");
    
    // Test 4: Search for partial command
    printf("Test 4: Search for partial command\n");
    CommandHandler h4 = trie_search(root, "ad");
    assert(h4 == NULL);
    printf("✓ 'ad' not found (correct)\n\n");
    
    // Test 5: Case sensitivity
    printf("Test 5: Case sensitivity\n");
    CommandHandler h5 = trie_search(root, "ADD");
    assert(h5 == NULL);
    printf("✓ 'ADD' != 'add' (case sensitive)\n\n");
    
    // Test 6: Empty string
    printf("Test 6: Empty string search\n");
    CommandHandler h6 = trie_search(root, "");
    assert(h6 == NULL);
    printf("✓ Empty string returns NULL\n\n");
    
    // Test 7: Count commands
    printf("Test 7: Count commands\n");
    int count = trie_count_commands(root);
    assert(count == 2);
    printf("✓ Command count: %d\n\n", count);
    
    // Cleanup
    trie_free(root);
    printf("All tests passed! ✓\n");
}
```

### **Debugging Helper Functions**

```c
// Print Trie structure (DFS)
void trie_print(TrieNode* root, char* buffer, int depth) {
    if (root == NULL) {
        return;
    }
    
    if (root->is_command) {
        buffer[depth] = '\0';
        printf("Command: '%s' → handler at %p\n", 
               buffer, (void*)root->handler);
    }
    
    for (int i = 0; i < 256; i++) {
        if (root->children[i] != NULL) {
            buffer[depth] = (char)i;
            trie_print(root->children[i], buffer, depth + 1);
        }
    }
}

// Validate Trie integrity
int trie_validate(TrieNode* root) {
    if (root == NULL) {
        return 1;
    }
    
    // Check consistency
    if (root->is_command && root->handler == NULL) {
        printf("Error: is_command=1 but handler=NULL\n");
        return 0;
    }
    
    // Recursively validate children
    for (int i = 0; i < 256; i++) {
        if (root->children[i] != NULL) {
            if (!trie_validate(root->children[i])) {
                return 0;
            }
        }
    }
    
    return 1;
}
```

### **Performance Benchmarking**

```c
#include <time.h>

void benchmark_trie(void) {
    printf("Benchmarking Trie Performance\n\n");
    
    TrieNode* root = trie_create();
    
    // Register commands
    const char* commands[] = {
        "add", "subtract", "multiply", "divide", 
        "help", "exit", "clear", "history", 
        "save", "load"
    };
    int num_commands = 10;
    
    for (int i = 0; i < num_commands; i++) {
        trie_insert(root, commands[i], (CommandHandler)NULL);
    }
    
    // Benchmark search
    clock_t start = clock();
    int iterations = 1000000;
    
    for (int i = 0; i < iterations; i++) {
        trie_search(root, "subtract");
    }
    
    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    
    printf("Performed %d searches\n", iterations);
    printf("Time: %.4f seconds\n", elapsed);
    printf("Per search: %.6f ms\n", (elapsed / iterations) * 1000);
    printf("Per search: %.2f microseconds\n", 
           (elapsed / iterations) * 1000000);
    
    trie_free(root);
}
```

---

## Integration with Your Project

### **File Structure**

```
src/
├─ main.c              ← main() initializes Trie
├─ trie.c              ← Trie implementation
├─ trie.h              ← Trie interface
├─ parser.c            ← Uses trie_search()
├─ command.c           ← Handler functions
├─ utils.c
└─ ...
```

### **Header File: `trie.h`**

```c
#ifndef TRIE_H
#define TRIE_H

typedef void (*CommandHandler)(const char** args, int argc);

typedef struct TrieNode {
    struct TrieNode* children[256];
    CommandHandler handler;
    int is_command;
    char* command_name;
} TrieNode;

// Core operations
TrieNode* trie_create(void);
void trie_insert(TrieNode* root, const char* command, 
                CommandHandler handler);
CommandHandler trie_search(TrieNode* root, const char* command);
void trie_delete(TrieNode* root, const char* command);
void trie_free(TrieNode* root);

// Utility functions
int trie_count_commands(TrieNode* root);
int trie_validate(TrieNode* root);

#endif // TRIE_H
```

### **Integration in main.c**

```c
#include "trie.h"
#include "command.h"
#include "parser.h"

int main(void) {
    // Initialize Trie
    TrieNode* registry = trie_create();
    
    // Register commands
    trie_insert(registry, "add", handle_add);
    trie_insert(registry, "subtract", handle_subtract);
    trie_insert(registry, "multiply", handle_multiply);
    trie_insert(registry, "divide", handle_divide);
    trie_insert(registry, "help", handle_help);
    trie_insert(registry, "exit", handle_exit);
    
    // Validate Trie
    if (!trie_validate(registry)) {
        fprintf(stderr, "Error: Trie validation failed\n");
        return EXIT_FAILURE;
    }
    
    printf("Welcome to CLI Calculator\n");
    printf("Type 'help' for available commands\n");
    printf("(%d commands registered)\n\n", 
           trie_count_commands(registry));
    
    // REPL loop
    while (1) {
        printf("> ");
        fflush(stdout);
        
        char input[256];
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        process_command(registry, input);
    }
    
    // Cleanup
    trie_free(registry);
    return EXIT_SUCCESS;
}
```

---

## Summary

### **Why Trie is Ideal for Your Project**

| Aspect | Why Trie? |
|--------|-----------|
| **Speed** | $O(k)$ lookup, command length typically ≤ 20 |
| **Reliability** | Deterministic, no collisions |
| **Scalability** | Remains fast even with 1000+ commands |
| **Extensibility** | Easy to add new commands |
| **Features** | Natural support for autocomplete |
| **Memory** | ~130 KB for typical CLI apps |
| **Clarity** | Code structure mirrors command tree |

### **Key Takeaways**

```
1. Trie = Prefix Tree
   └─ Each node = one character
   └─ Path from root = command

2. Your Registry = Trie with Handlers
   └─ Each leaf = handler function pointer

3. Lookup = Traverse Path
   └─ One step per character
   └─ O(k) time where k = command length

4. Perfect for CLIs
   └─ Fast (microseconds)
   └─ Simple (intuitive)
   └─ Extensible (easy to add commands)
```

### **Performance Guarantee**

For your CLI application:
- **Any command lookup**: < 1 microsecond ✓
- **Memory overhead**: < 150 KB ✓
- **No worst-case degradation**: Guaranteed ✓
- **Autocomplete support**: Built-in ✓

**Trie is the optimal choice for your command registry!** 🎯

---

## Additional Resources

### **Related Data Structures**

```
Trie Family:
├─ Suffix Tree (find substrings)
├─ Ternary Search Tree (balanced Trie)
├─ Radix Tree (compressed Trie)
└─ Compact Trie (optimized for space)

When to Use Trie:
✓ String searching/storage
✓ Prefix matching
✓ Autocomplete
✓ Spell checking
✓ Dictionary implementation
✓ IP routing (longest prefix match)
```

### **C23 Optimization Opportunities**

```c
// Use C23 features for cleaner code

// 1. Designated initializers
TrieNode* node = (TrieNode*){
    .children = {NULL},  // All to NULL
    .handler = NULL,
    .is_command = 0,
    .command_name = NULL
};

// 2. Auto type inference (_Generic)
#define trie_insert(root, cmd, h) \
    _Generic((h), CommandHandler: trie_insert_impl)

// 3. Better error handling with _Bool
_Bool trie_validate(TrieNode* root) { ... }
```
