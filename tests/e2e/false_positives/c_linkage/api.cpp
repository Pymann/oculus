// OC-0262: api_version has C linkage from api.h; helper_count is a plain
// C++ function in the global namespace and is reported.
#include "api.h"

int helper_count(int value) {
    return value + 1;
}

int api_version(void) {
    return helper_count(1);
}
