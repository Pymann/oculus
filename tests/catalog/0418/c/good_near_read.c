int read_threshold = 10;

[[reproducible]] int read_above(int value)
{
    return value > read_threshold;   /* reading is allowed for reproducible */
}
