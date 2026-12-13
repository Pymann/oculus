#define MACRO_COUNT(first, last) ((last) - (first))

long macro_count(void)
{
    short low[4] = { 0 };
    short high[4] = { 0 };
    return MACRO_COUNT(low, high);
}
