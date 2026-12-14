#include <stdio.h>

struct field_logger {
    FILE *out;
    int lines;
};

void field_stop(struct field_logger *logger)
{
    (void)fclose(logger->out);
    (void)fprintf(logger->out, "%d lines\n", logger->lines);
}
