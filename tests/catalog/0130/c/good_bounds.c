struct packet {
    int length;
    char data[1];   /* trailing array: may be longer in memory */
};

char tail(const struct packet *item)
{
    return item->data[5];
}

int *past(int (*values)[4])
{
    return &(*values)[4];
}

int size_only(void)
{
    int values[4];
    return (int)sizeof values[9];
}
