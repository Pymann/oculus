#define DEFAULT_LIMIT 8

int macro_limit(int input)
{
    int limit = DEFAULT_LIMIT;
    return input < 8 ? input : 8;
}
