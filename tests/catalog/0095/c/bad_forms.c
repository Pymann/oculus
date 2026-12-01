struct counter {
    int value;
    int limit;
};

extern volatile int status_port;

int report(int first, int second);

int both(struct counter *counter)
{
    return report(counter->value = 3, counter->value);
}

int twice(int *slot)
{
    *slot = (*slot)++;
    return *slot;
}

int named(int count)
{
    count = count++ + 1;
    return count;
}

int sampled(void)
{
    return status_port + status_port;
}
