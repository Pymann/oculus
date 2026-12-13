#include <stdlib.h>

int sum8(const int values[8]);

struct flex_message {
    int length;
    int payload[];
};

int flex_sum(void)
{
    int result = -1;
    struct flex_message *message = malloc(sizeof *message + 8U * sizeof(int));
    if (message != NULL) {
        int index;
        message->length = 8;
        for (index = 0; index < 8; index++) {
            message->payload[index] = index;
        }
        result = sum8(message->payload);
        free(message);
    }
    return result;
}
