_Noreturn void fail(void);

static int checked(int value)
{
    if (value < 0) {
        fail();   /* not a return */
    }
    return value;
}
