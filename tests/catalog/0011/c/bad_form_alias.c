typedef unsigned int mask_t;

mask_t alias_mask(mask_t flags, mask_t bit)
{
    flags | bit;
    return flags;
}
