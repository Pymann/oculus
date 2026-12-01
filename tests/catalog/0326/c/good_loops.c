int compute(int input);

int loops(int limit)
{
    int total = 0;
    int last = -1;
    for (int index = 0; index < limit; ++index) {
        last = compute(index);
        total += last;
    }
    volatile int marker;
    marker = 1;
    return total;
}
