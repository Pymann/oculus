struct point {
    int x;
    int y;
};

/* one past the object may be formed, not read */
int is_end(struct point *item, const int *probe)
{
    const int *end = &item->x + 1;
    return probe == end;
}

/* the bytes of an object may be inspected through a character pointer */
int low_byte(void)
{
    int value = 258;
    const unsigned char *bytes = (const unsigned char *)&value;
    return bytes[1];
}
