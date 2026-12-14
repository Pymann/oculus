#include <stddef.h>
#include <string.h>

struct field_request {
    size_t length;
    const char *payload;
};

int field_handle(const struct field_request *request)
{
    char copy[request->length];
    (void)memcpy(copy, request->payload, request->length);
    return copy[0];
}
