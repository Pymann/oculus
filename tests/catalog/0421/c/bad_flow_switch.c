#include <stdlib.h>

double switch_value(const char *text, char kind)
{
    double value;
    switch (kind) {
    case 'i':
        value = (double)atoi(text);
        break;
    case 'l':
        value = (double)atol(text);
        break;
    default:
        value = atof(text);
        break;
    }
    return value;
}
