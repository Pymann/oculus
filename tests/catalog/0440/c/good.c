#include <stdint.h>

double scale(int32_t value)
{
    double result = value;   /* double holds every int32_t exactly */
    float rough = (float)value;   /* explicit: accepted */
    return result + rough;
}
