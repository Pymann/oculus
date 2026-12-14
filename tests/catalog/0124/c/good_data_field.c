int sum8(const int values[8]);

struct field_frame {
    int id;
    int items[8];
};

int field_sum(const struct field_frame *frame)
{
    return sum8(frame->items);
}
