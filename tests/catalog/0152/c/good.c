#define NAME(x) #x
#define SHOW(x) show_value(NAME(x), (x))

void show_value(const char *name, int value);

static void report(int count)
{
    SHOW(count);
}
