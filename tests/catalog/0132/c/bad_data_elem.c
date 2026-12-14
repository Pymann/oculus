int elem_order(void)
{
    char red[4];
    char blue[4];
    char *slots[2];
    slots[0] = red;
    slots[1] = blue;
    return slots[0] > slots[1];
}
