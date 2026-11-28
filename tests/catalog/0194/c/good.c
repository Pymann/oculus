_Noreturn void halt(void);

static _Noreturn void fail(const char *reason)
{
    (void)reason;
    halt();
}

static void maybe_fail(int code)
{
    if (code != 0) {
        halt();
    }
}
