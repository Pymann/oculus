int consume(int *budget);

int ready(int enabled, int *budget)
{
    return enabled && consume(budget);
}
