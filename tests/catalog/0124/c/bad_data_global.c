int sum8(const int values[8]);

static int global_samples[6];

int global_total(void)
{
    return sum8(global_samples);
}
