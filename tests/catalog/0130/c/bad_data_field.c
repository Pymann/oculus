struct window {
    int samples[4];
    int count;
};

void field_store(struct window *item, int value)
{
    item->samples[4] = value;   /* not the trailing member: no flexible array */
    item->count = 5;
}
