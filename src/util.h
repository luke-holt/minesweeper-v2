#ifndef UTIL_H
#define UTIL_H

#include <stdlib.h>

void die(const char *fmt, ...);
void *ecalloc(int nmemb, int size);
void *erealloc(void *ptr, int size);
char *util_load_file(const char *path);

#define arrlen(arr) (sizeof((arr))/sizeof(*(arr)))
#define between(a, min, max) (((a) >= (min)) && ((a) <= (max)))

#define ASSERT(cond, ...) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "PANIC %s:%d %s() : ", __FILE__, __LINE__, __func__); \
            die(__VA_ARGS__); \
        } \
    } while (0)

#define da_init(da, cap) \
    do { \
        (da).count = 0; \
        (da).capacity = (cap); \
        (da).items = ecalloc((da).capacity, sizeof(*(da).items)); \
    } while (0)

#define da_delete(da) \
    do { \
        free((da).items); \
        (da).count = 0; \
        (da).capacity = 0; \
        (da).items = NULL; \
    } while (0)

#define da_clear(da) \
    do { \
        (da).count = 0; \
    } while (0)

#define da_append(da, item) \
    do { \
        ASSERT((da).capacity > 0, "da_append: uninitialized da"); \
        if ((da).count == (da).capacity) { \
            (da).capacity *= 2; \
            (da).items = erealloc((da).items, sizeof(*(da).items) * (da).capacity); \
        } \
        (da).items[(da).count++] = (item); \
    } while (0)

#define da_append_many(da, list, n) \
    do { \
        for (int daamidx = 0; daamidx < (n); daamidx++) { \
            da_append((da), (list)[daamidx]); \
        } \
    } while (0)

#define da_sizeof(da) ((da).count * sizeof(*(da).items))

#endif
