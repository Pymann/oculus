struct pair_buffers {
    char input[8];
    char output[8];
};

long field_offset(struct pair_buffers *item)
{
    return &item->output[0] - &item->input[0];   /* two member arrays */
}
