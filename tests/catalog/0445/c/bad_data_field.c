struct field_stats {
    long total;
    long samples;
};

long field_mean(const long *values, int count)
{
    struct field_stats stats = { 0, 0 };
    int index;
    for (index = 0; index < count; ++index) {
        stats.total += values[index];
        stats.samples++;
    }
    return stats.total / stats.samples;
}
