#include <signal.h>
#include <stdlib.h>

static _Noreturn void on_fpe(int code)
{
    (void)code;
    _Exit(EXIT_FAILURE);
}

static void install(void)
{
    (void)signal(SIGFPE, &on_fpe);
}
