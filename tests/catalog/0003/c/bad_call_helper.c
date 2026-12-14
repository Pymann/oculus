static const unsigned helper_flags = 0x3u;

static void clear_bits(const unsigned *flags)
{
    *(unsigned *)flags = 0u;
}

void helper_reset_flags(void)
{
    clear_bits(&helper_flags);
}
