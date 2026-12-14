struct limits {
    int low;
    int high;
};

static const struct limits field_defaults = { 0, 100 };

void field_widen(int high)
{
    ((struct limits *)&field_defaults)->high = high;
}
