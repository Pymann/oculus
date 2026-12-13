struct cursor {
    int position;
    int length;
};

int field_advance(struct cursor *cursor)
{
    return (++cursor->position) + cursor->position;
}
