struct field_entry {
    char label[16];
    int count;
};

static void field_capitalise(void)
{
    struct field_entry entry = {"apple", 3};
    entry.label[0] = 'A';
}
