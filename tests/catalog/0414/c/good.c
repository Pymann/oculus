static const int counter = 1;
extern const int counter;   /* refers to the static one: internal linkage in both */

static int next(int value)
{
    return value + counter;
}

static int previous(int value)
{
    return value - counter;
}
