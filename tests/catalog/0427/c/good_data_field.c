struct field_entry {
    const int id;
    int hits;
};

static void field_touch(struct field_entry *entry)
{
    entry->hits++;
}
