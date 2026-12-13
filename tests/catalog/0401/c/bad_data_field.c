struct field_rect {
    int left;
    int top;
    int right;
    int bottom;
};

int field_bottom(struct field_rect *rect)
{
    const int *last = &rect->left + 3;
    return *last;
}
