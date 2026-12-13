struct elem_entry {
    int key;
    int value;
};

static struct elem_entry *elem_slots[8];

int elem_register(int index, int key)
{
    struct elem_entry entry;
    if ((index < 0) || (index >= 8)) {
        return -1;
    }
    entry.key = key;
    entry.value = 0;
    elem_slots[index] = &entry;
    return 0;
}
