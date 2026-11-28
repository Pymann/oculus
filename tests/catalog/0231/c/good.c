#define IS_TEXT(x) _Generic((x), char *: 1, const char *: 1, default: 0)

static int check(char *text)
{
    return IS_TEXT(text);
}
