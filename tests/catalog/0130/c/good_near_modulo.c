int ring_next(const int ring[8], unsigned int position)
{
    int local[8] = { 0 };
    unsigned int slot = (position + 1U) % 8U;
    local[slot] = ring[0];
    return local[slot];
}
