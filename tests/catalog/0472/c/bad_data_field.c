struct field_item {
    char *label;
    int count;
};

void field_relabel(void)
{
    struct field_item item = {"apple", 3};
    item.label[0] = 'A';
}
