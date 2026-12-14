/* OC-0335 on the path engine: a pointer to a local object of a block that has
   ended.  Copies, a while loop, a nested block, a switch; set again, used only
   inside the block and correlated tests are fine. */
int pick(int flag, int seed)
{
    const int *chosen = &seed;
    if (flag > 0) {
        int doubled = seed * 2;
        chosen = &doubled;
    }
    return *chosen;
}

int copied(int seed)
{
    int *first;
    int *second;
    {
        int value = seed + 1;
        first = &value;
    }
    second = first;
    return second[0];
}

int nested(int seed)
{
    int *outer = &seed;
    {
        int middle = seed;
        {
            int inner = middle + 1;
            outer = &inner;
        }
        middle += *outer;
        seed = middle;
    }
    return seed;
}

int reset_after(int seed)
{
    int *pointer = &seed;
    {
        int value = seed * 3;
        pointer = &value;
        seed += *pointer;
    }
    pointer = &seed;
    return *pointer;
}

int while_round(int count)
{
    int total = 0;
    int *last = &total;
    while (count > 0) {
        int step = count;
        total += *last;
        last = &step;
        count--;
    }
    return total;
}

int guarded(int flag, int seed)
{
    int *pointer = &seed;
    if (flag != 0) {
        int value = seed;
        pointer = &value;
        seed += *pointer;
        pointer = &seed;
    }
    return *pointer;
}
