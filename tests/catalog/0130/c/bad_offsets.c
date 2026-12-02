struct frame {
    int values[3];
    int count;
};

int third(struct frame *item)
{
    const int last = 3;
    int *end = item->values + 3;
    (void)end;
    return item->values[last];
}

int before(void)
{
    int values[4] = { 0 };
    int *first = values - 1;
    return (first != 0) ? values[0] : 0;
}
