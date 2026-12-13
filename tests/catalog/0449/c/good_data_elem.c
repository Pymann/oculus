#include <stdlib.h>
#include <string.h>

struct elem_message {
    size_t length;
    char text[];
};

struct elem_message *elem_message_new(const char *text)
{
    const size_t length = strlen(text);
    struct elem_message *message = malloc(sizeof *message + length + 1U);
    if (message != NULL) {
        message->length = length;
        (void)memcpy(message->text, text, length + 1U);
    }
    return message;
}
