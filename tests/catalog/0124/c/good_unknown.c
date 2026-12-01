int sum8(const int values[8]);

/* a pointer of unknown extent: the caller's contract, not reported */
int forward(const int *values)
{
    return sum8(values);
}

int middle(void)
{
    int samples[12] = { 0 };
    return sum8(samples + 4);
}
