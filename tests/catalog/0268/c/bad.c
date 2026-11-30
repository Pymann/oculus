unsigned int scaled_ticks(unsigned int factor)
{
    unsigned int ticks;
    __asm__ volatile ("rdtsc" : "=a"(ticks) : : "edx");
    if (factor > 1u) {
        ticks = ticks / factor;
    }
    return ticks;
}
