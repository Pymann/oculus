long elem_slots(void)
{
    char red[8];
    char blue[8];
    char *slots[2];
    slots[0] = red;
    slots[1] = blue;
    return slots[1] - slots[0];
}
