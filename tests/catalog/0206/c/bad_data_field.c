#include <stdio.h>
#include <time.h>

struct span {
    const char *start_text;
    const char *end_text;
};

void field_print(time_t start, time_t end)
{
    struct span text;
    text.start_text = ctime(&start);
    text.end_text = ctime(&end);
    if ((text.start_text != NULL) && (text.end_text != NULL)) {
        (void)printf("from %s to %s", text.start_text, text.end_text);
    }
}
