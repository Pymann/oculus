struct counter {
    int value;
    int limit;
};

int other_member(struct counter *counter)
{
    return counter->value++ + counter->limit;
}

int updated(int *slot)
{
    *slot = *slot + 1;
    return *slot;
}

/* different pointers: possibly the same object, not reported */
int separate(int *left, const int *right)
{
    return (*left)++ + *right;
}
