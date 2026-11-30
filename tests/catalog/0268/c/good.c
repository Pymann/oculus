static unsigned int read_ticks(void)
{
    unsigned int ticks;
    __asm__ volatile ("rdtsc" : "=a"(ticks) : : "edx");
    return ticks;
}

unsigned int scaled_ticks(unsigned int factor)
{
    unsigned int ticks = read_ticks();
    if (factor > 1u) {
        ticks = ticks / factor;
    }
    return ticks;
}
