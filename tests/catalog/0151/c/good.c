#define NAME(x) #x
#define JOIN(a, b) a ## b

static const char *name(void)
{
    const int JOIN(item, _count) = 2;
    return (item_count > 0) ? NAME(item) : "";
}
