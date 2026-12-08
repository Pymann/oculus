/* OC-0254, OC-0337: a function with C linkage defined in a header that is
 * shared with C cannot use nullptr or the C++ casts; it is not reported. */
#ifndef SHARED_H
#define SHARED_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
inline int shared_flag(const char *text) {
    return text == NULL ? 0 : (int)1L;
}
#ifdef __cplusplus
}
#endif
#endif
