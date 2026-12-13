struct ring {
    int items[8];
    int count;
};

long field_used(const struct ring *item)
{
    const int *last = &item->items[7];
    return last - &item->items[0];
}
