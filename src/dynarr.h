#ifndef DYNARR_DYNAMIC_ARRAY_HEADER
#define DYNARR_DYNAMIC_ARRAY_HEADER

#include <stddef.h>
#include <stdlib.h>
#include <assert.h>

#define DYNARR_INIT_CAPACITY 64

// Dynamic Array should follow the prototype
// to use the functionalties.
// typedef struct{
//     Base_Type* data;
//     size_t size;
//     size_t capacity;
// } Your_Type;

#define dynarr_init(dyanrr)\
do {\
    *(dynarr) = {0};\
} while(0)

#define dynarr_reserve(dynarr, ressize)\
do {\
    if((ressize) > (dynarr)->capacity){\
        (dynarr)->capacity = (ressize);\
        (dynarr)->data = realloc((dynarr)->data, (dynarr)->capacity * sizeof(*((dynarr)->data)));\
        assert((dynarr)->data != NULL);\
    }\
} while(0)

#define dynarr_append(dynarr, item)\
do {\
    if((dynarr)->size+1 >= (dynarr)->capacity){\
        (dynarr)->capacity = ((dynarr)->capacity == 0) ? (DYNARR_INIT_CAPACITY) : ((dynarr)->capacity << 1);\
        (dynarr)->data = realloc((dynarr)->data, (dynarr)->capacity * sizeof(*((dynarr)->data)));\
        assert((dynarr)->data != NULL);\
    }\
    (dynarr)->data[(dynarr)->size++] = (item);\
} while(0)

#define dynarr_appendn(dynarr, items, count)\
do {\
    if((dynarr)->size+(count) >= (dynarr)->capacity){\
        (dynarr)->capacity = ((dynarr)->capacity == 0) ? (DYNARR_INIT_CAPACITY) : ((dynarr)->capacity << 1);\
        while((dynarr)->size+(count) >= (dynarr)->capacity)\
            (dynarr)->capacity = ((dynarr)->capacity << 1);\
        (dynarr)->data = realloc((dynarr)->data, (dynarr)->capacity * sizeof(*((dynarr)->data)));\
        assert((dynarr)->data != NULL);\
    }\
    memcpy((dynarr)->data + (dynarr)->size, (items), (count) * sizeof(*((dynarr)->data)));\
    (dynarr)->size += (count);\
} while(0)

#define dynarr_copy(dest, src)\
do {\
    dynarr_free((dest));\
    dynarr_appendn((dest), (src)->data, (src)->size);\
} while(0)

#define dynarr_clear(dynarr)\
do {\
    (dynarr)->size = 0;\
} while(0)

#define dynarr_free(dynarr)\
do {\
    (dynarr)->capacity = 0;\
    (dynarr)->size = 0;\
    free((dynarr)->data);\
    (dynarr)->data = NULL;\
} while(0)

#endif
