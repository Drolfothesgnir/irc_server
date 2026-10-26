#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do {                               \
    if (!(condition)) {                                     \
        fprintf(                                            \
            stderr,                                         \
            "CHECK FAILED: %s:%d: %s\n",                    \
            __FILE__,                                       \
            __LINE__,                                       \
            #condition                                      \
        );                                                  \
        exit(EXIT_FAILURE);                                 \
    }                                                       \
} while (0)
