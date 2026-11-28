/* A hardware register: never referenced in code, but placed by the linker. */
extern volatile unsigned int watchdog_kick;
volatile unsigned int watchdog_kick;

static int idle(void)
{
    return 0;
}
