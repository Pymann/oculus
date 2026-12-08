// OC-0254, OC-0337: api_parse has C linkage from api.h, but it is defined in
// a C++ source file: it is C++ code and both are reported (lines 9 and 10).
// shared_flag in shared.h is code shared with C and is not reported.
#include <stddef.h>
#include "api.h"
#include "shared.h"

int api_parse(const char *text) {
    const char *end = NULL;
    return (int)(text != end) + shared_flag(text);
}
