_Noreturn void halt(void);
_Noreturn void restart(int code);

static _Noreturn void fail(int code)
{
    if (code != 0) {
        restart(code);
    }
    halt();
}
