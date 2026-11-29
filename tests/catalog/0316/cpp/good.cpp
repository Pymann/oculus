#define DECLARE_COUNTER(name) static int name = 0
#define RETURN_IF_NULL(p) if ((p) == nullptr) { return -1; }
#define NOTHING(x)
#define IS_0_EQ_0(...) ,
#define UNUSED(x) (void)(x)
#define TWICE(m, x) m(m(x))
#define TRACE_LINE(x) ((x) + __LINE__)

DECLARE_COUNTER(hits);

int run(int *p)
{
    RETURN_IF_NULL(p);
    NOTHING(*p);
    UNUSED(p);
    TWICE(NOTHING, *p);
    return hits + TRACE_LINE(0);
}
