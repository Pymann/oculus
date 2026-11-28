#include <stdalign.h>

extern alignas(16) const int buffer[4];
alignas(16) const int buffer[4] = { 0 };
