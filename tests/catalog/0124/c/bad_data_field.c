int sum8(const int values[8]);

struct field_record {
    int count;
    int items[4];
};

int field_total(const struct field_record *record)
{
    return sum8(record->items);
}
