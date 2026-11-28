long platform_ticks(void);

static long now(void)
{
    return platform_ticks();
}
