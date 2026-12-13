struct header {
    int kind;
    int length;
    int flags;
};

int field_order(const struct header *item)
{
    return &item->kind < &item->flags;   /* members of one structure */
}
