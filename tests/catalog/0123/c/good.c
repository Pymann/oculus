/* Every branch sets the result that the single return gives back. */
static int sign(int value)
{
    int result = 0;
    if (value > 0) {
        result = 1;
    } else if (value < 0) {
        result = -1;
    } else {
        result = 0;
    }
    return result;
}

/* A call of a _Noreturn function ends a path without a return. */
_Noreturn void fail(void);

/* The path through fail() needs no return. */
static int checked(int value)
{
    if (value < 0) {
        fail();
    }
    return value;
}
