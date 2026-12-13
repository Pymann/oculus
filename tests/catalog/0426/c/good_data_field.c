struct field_header {
    int length;
    char kind;
};

int field_length(struct field_header header)
{
    return *(int *)&header;   /* the first member is an int */
}
