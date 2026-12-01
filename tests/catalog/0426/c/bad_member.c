struct sample {
    int count;
    float level;
};

int level_bits(const struct sample *item)
{
    return ((const int *)&item->level)[0];
}
