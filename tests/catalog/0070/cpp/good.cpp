unsigned int flags(bool enabled, unsigned int level)
{
    return enabled ? (level << 1U) : 0U;
}
