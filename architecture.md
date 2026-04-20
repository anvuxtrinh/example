# Project Architecture

## Overview

This is a **Command-Line Interface (CLI) Application** written in C23 with CMake build system. It implements an efficient command lookup and execution system using a Trie data structure for command registry.

## System Architecture Diagram

```
┌─────────────────────────────────────────────────────────┐
│                      main.c                             │
│                   (Application Entry)                   │
└────────────────────┬────────────────────────────────────┘
                     │
                     ▼
        ┌────────────────────────┐
        │      parser.c/h        │
        │   (Input Parsing)      │
        │  - Tokenizes input     │
        │  - Validates syntax    │
        │  - Extracts arguments  │
        └────────────┬───────────┘
                     │
        ┌────────────┴──────────────┐
        │                           │
        ▼                           ▼
    ┌────────────┐         ┌──────────────┐
    │  trie.c/h  │         │ command.c/h  │
    │  (Registry)│         │  (Execution) │
    │ - Lookup   │         │ - Handlers   │
    │ - Storage  │         │ - Dispatch   │
    └────────────┘         └──────────────┘
        │                           │
        └────────────┬──────────────┘
                     ▼
        ┌────────────────────────┐
        │     utils.c/h          │
        │  (Helper Functions)    │
        │  - String ops          │
        │  - Memory mgmt         │
        └────────────────────────┘

Data Structures Layer:
├── dynarr.h   → Dynamic Array abstraction
├── cstr.h     → C String utilities
└── Trie nodes → Command registry structure
```

## Component Details

### 1. **Entry Point: `main.c`**

**Responsibility**: Application initialization and main loop

**Typical Flow**:
```c
1. Initialize command registry (Trie)
2. Enter REPL (Read-Eval-Print Loop)
3. Read user input
4. Pass to parser
5. Execute command
6. Cleanup and exit
```

---

### 2. **Parser: `parser.c / parser.h`**

**Responsibility**: Transform raw input into structured command tokens

**Key Operations**:
- **Tokenization**: Split input string into command + arguments
  - Example: `"add 5 10"` → `["add", "5", "10"]`
- **Validation**: Check syntax correctness
- **Extraction**: Parse flags and arguments
- **Error Handling**: Return parse errors with context

**Data Flow**:
```
Raw Input String
    ↓
[Lexical Analysis]
    ↓
Token Array (dynarr)
    ↓
Command + Arguments
```

---

### 3. **Trie Registry: `trie.c / trie.h`**

**Responsibility**: Efficient command lookup and storage

**Key Features**:
- **Prefix-based Search**: $O(k)$ complexity where $k$ = command length
- **Autocomplete Support**: Find all commands starting with prefix
- **Fast Registration**: Add new commands in $O(k)$ time

**Node Structure** (typical):
```c
struct TrieNode {
    struct TrieNode* children[256];  // All byte values
    void (*handler)(const char** args, int argc);  // Command function pointer
    int is_command;                   // Flag: is this a complete command?
};
```

**Operations**:
- `trie_insert()`: Register command with handler function
- `trie_search()`: Find command handler by name
- `trie_delete()`: Remove command from registry

---

### 4. **Command Executor: `command.c / command.h`**

**Responsibility**: Execute parsed commands with their arguments

**Key Functions**:
- **Command Registry**: Map command names to handler functions
  - Example: `"add"` → `handle_add_command()`
  - Example: `"help"` → `handle_help_command()`

- **Dispatch**: Route to correct handler based on Trie lookup

- **Handler Signatures**:
```c
typedef void (*CommandHandler)(const char** args, int argc);
```

- **Built-in Commands** (likely):
  - `help`: Display available commands
  - `exit`: Terminate application
  - Custom domain-specific commands

---

### 5. **Utilities: `utils.c / utils.h`**

**Responsibility**: Shared helper functions

**Typical Utilities**:
- **String Operations**: `str_trim()`, `str_split()`, `str_concat()`
- **Memory Management**: Safe allocation/deallocation wrappers
- **Logging**: Debug output and error reporting
- **Validation**: Input sanitization

---

### 6. **Data Structures**

#### **`dynarr.h`** – Dynamic Array

```c
// Generic dynamic array for storing tokens, arguments, etc.
// Typical Operations:
// - dynarr_create(initial_capacity)
// - dynarr_push(array, element)
// - dynarr_get(array, index)
// - dynarr_free(array)

// Usage in parser:
// dynarr_push(tokens, "command");
// dynarr_push(tokens, "arg1");
```

**Why Dynamic Array?**
- Unknown number of arguments at compile time
- Efficient memory usage (grows as needed)
- Automatic resizing (typically doubles capacity)

#### **`cstr.h`** – C String Utilities

```c
// Safe C string operations
// Typical Functions:
// - cstr_len(str)
// - cstr_copy(dest, src, max_len)
// - cstr_concat(dest, src, max_len)
// - cstr_equals(str1, str2)
// - cstr_trim(str)
// - cstr_split(str, delimiter)
```

**Why Wrapper?**
- C string functions are error-prone
- Buffer overflow protection
- Consistent API across project

---

## Data Flow Diagram

```
User Types: "add 5 10"
    ↓
┌─────────────────────────────┐
│ main.c: fgets() reads input │
└──────────┬──────────────────┘
           ▼
┌─────────────────────────────────────┐
│ parser.c: cstr_split(input, " ")    │
│ Result: ["add", "5", "10"]          │
└──────────┬──────────────────────────┘
           ▼
┌─────────────────────────────────────┐
│ trie.c: trie_search("add")          │
│ Returns: handler function pointer   │
└──────────┬──────────────────────────┘
           ▼
┌─────────────────────────────────────┐
│ command.c: dispatch to handler      │
│ Call: handle_add(["5", "10"], 2)    │
└──────────┬──────────────────────────┘
           ▼
┌─────────────────────────────────────┐
│ Execute: 5 + 10 = 15                │
│ Output result to user               │
└─────────────────────────────────────┘
```

---

## Build System: CMake

**Typical CMakeLists.txt structure**:

```cmake
cmake_minimum_required(VERSION 3.15)
project(CommandLineApp C CXX)

set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 17)

# Source files
set(SOURCES
    src/main.c
    src/parser.c
    src/command.c
    src/trie.c
    src/utils.c
)

# Headers
include_directories(src)

# Executable
add_executable(app ${SOURCES})

# Compiler flags
target_compile_options(app PRIVATE -Wall -Wextra -Wpedantic)
```

---

## Memory Management Strategy

```
Initialization:
├── Create Trie registry
├── Initialize command handlers
└── Allocate parser buffers

Main Loop:
├── Allocate: parse input
├── Use: lookup & execute
└── Free: temporary allocations (tokens, etc.)

Cleanup:
├── Free Trie nodes recursively
├── Free dynamic arrays
└── Exit cleanly
```

---

## Error Handling Flow

```
User Input
    ↓
[Parser Validation]
    ├─ Syntax error? → Print error message
    ├─ Empty input? → Skip/prompt again
    └─ Valid? → Continue
         ↓
    [Trie Lookup]
        ├─ Command not found? → Print "Unknown command"
        └─ Found? → Continue
             ↓
        [Execute Handler]
            ├─ Runtime error? → Print error
            └─ Success? → Print result
                 ↓
            [Return to loop]
```

---

## Key Design Patterns

| Pattern | Location | Purpose |
|---------|----------|---------|
| **Registry Pattern** | trie.c | Map commands to handlers |
| **Strategy Pattern** | command.c | Different handlers for different commands |
| **Factory Pattern** | parser.c | Create token arrays dynamically |
| **RAII-like** | utils.c | Safe resource management |

---

## Complexity Analysis

| Operation | Component | Complexity |
|-----------|-----------|------------|
| Command lookup | trie.c | $O(k)$ where $k$ = command length |
| Parse input | parser.c | $O(n)$ where $n$ = input length |
| Execute command | command.c | $O(1)$ (direct function call) |
| Memory allocation | dynarr.h | Amortized $O(1)$ |

---

## Dependencies & Relationships

```
main.c
  ├─ depends on: parser.h, utils.h
  └─ uses: dynarr.h (indirectly)

parser.c/h
  ├─ depends on: cstr.h, dynarr.h, utils.h
  └─ produces: token arrays

trie.c/h
  ├─ depends on: utils.h, command.h
  └─ stores: command handlers

command.c/h
  ├─ depends on: trie.h, utils.h
  └─ implements: all command handlers

utils.c/h
  ├─ depends on: cstr.h, dynarr.h
  └─ used by: all other modules

Data Structure Headers (No dependencies):
  ├─ cstr.h: Pure C string utilities
  └─ dynarr.h: Generic dynamic array
```

---

## Compilation Process

```
┌─────────────────────────────┐
│   CMakeLists.txt            │
└─────────┬───────────────────┘
          ▼
┌─────────────────────────────┐
│ cmake . (Generate Makefiles)│
└─────────┬───────────────────┘
          ▼
┌──────────────────────────────────┐
│ make (Compile all .c files)      │
│ ├─ main.c → main.o              │
│ ├─ parser.c → parser.o          │
│ ├─ command.c → command.o        │
│ ├─ trie.c → trie.o              │
│ └─ utils.c → utils.o            │
└─────────┬──────────────────────┘
          ▼
┌──────────────────────────────────┐
│ Link all .o files → executable   │
│ Output: ./app                    │
└──────────────────────────────────┘
```

---

## Runtime Workflow

```
1. START: ./app
   ↓
2. main(): Initialize Trie + register commands
   ├─ trie_insert("add", handle_add)
   ├─ trie_insert("subtract", handle_subtract)
   ├─ trie_insert("help", handle_help)
   └─ trie_insert("exit", handle_exit)
   ↓
3. REPL Loop:
   ┌─ printf("> ")  // Show prompt
   ├─ fgets() reads: "add 5 10"
   ├─ parser_parse() → ["add", "5", "10"]
   ├─ trie_search("add") → function pointer
   ├─ command_dispatch(handler, args)
   ├─ handle_add(["5", "10"], 2)
   │  └─ Calculate & print: 15
   ├─ free(tokens)  // Cleanup
   └─ Loop until "exit" command
   ↓
4. Cleanup: Free Trie, exit(0)
```

---

## File Responsibilities Summary

| File | Lines (Est.) | Purpose |
|------|-------------|---------|
| `main.c` | 50-100 | Entry, REPL loop |
| `parser.c/h` | 100-150 | Input tokenization |
| `trie.c/h` | 150-200 | Command registry |
| `command.c/h` | 100-150 | Command handlers |
| `utils.c/h` | 80-120 | Helper functions |
| `dynarr.h` | 50-80 | Generic array |
| `cstr.h` | 50-80 | String utilities |

---

## Future Extension Points

```
Add New Command:
1. Implement handler: void handle_newcmd(const char** args, int argc)
2. Register in main(): trie_insert("newcmd", handle_newcmd)
3. Add help text in handle_help()
4. Done! No other files need changes (clean design)

Add Feature:
- New data structure? → Create header file (e.g., hashmap.h)
- Shared utility? → Add to utils.c/h
- New validator? → Extend parser.c/h
```

---

## Strengths of This Architecture

✅ **Modular**: Clear separation of concerns  
✅ **Efficient**: Trie provides $O(k)$ command lookup  
✅ **Extensible**: Easy to add new commands  
✅ **Type-Safe** (with C23): Modern C features available  
✅ **Testable**: Each component can be tested independently  
✅ **CMake**: Cross-platform build system  

---

## Typical Use Case

This architecture is ideal for:
- **Interactive CLI tools** (calculators, shells, REPL environments)
- **Command-line utilities** with multiple subcommands
- **Configuration parsers** with command validation
- **Game engines** with console debugging interfaces
- **Educational projects** demonstrating C data structures