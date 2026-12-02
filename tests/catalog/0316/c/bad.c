#define SQUARE(x) ((x) * (x))
#define CAST_TO(T, x) ((T)(x))
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

int run(int value)
{
    int items[4] = { 0 };
    return SQUARE(value) + CAST_TO(int, 2.5) + (int)ARRAY_LEN(items);
}
