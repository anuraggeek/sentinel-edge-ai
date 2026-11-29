/* src/common/assert_handler.h */
#ifndef ASSERT_HANDLER_H
#define ASSERT_HANDLER_H

void assert_handler(const char *file, int line);

#define ASSERT(expr)                                                                               \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            assert_handler(__FILE__, __LINE__);                                                    \
        }                                                                                          \
    } while (0)

#endif
