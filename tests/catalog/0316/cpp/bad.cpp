#define CAST_TO(T, x) ((T)(x))
#define APPLY(f, x) f(x)
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#define SQUARE(x) ((x) * (x))

static int twice(int value)
{
    return 2 * value;
}

int run(int value)
{
    int items[4] = { 0 };
    return CAST_TO(int, 2.5) + APPLY(twice, value) + static_cast<int>(ARRAY_LEN(items)) + SQUARE(value);
}
