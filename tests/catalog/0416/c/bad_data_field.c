#include <stdio.h>

struct field_point {
    char axis;
    int position;
};

struct field_message {
    int identifier;
    struct field_point point;
};

void field_save(FILE *file, int identifier, int position)
{
    struct field_message message;
    message.identifier = identifier;
    message.point.axis = 'x';
    message.point.position = position;
    (void)fwrite(&message, sizeof message, 1, file);
}
