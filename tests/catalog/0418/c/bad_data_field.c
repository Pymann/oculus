struct field_stats {
    int count;
    int sum;
};

static struct field_stats field_totals;

[[reproducible]] int field_add(int value)
{
    field_totals.sum += value;
    return value;
}
