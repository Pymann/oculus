static int separate_reads;
static int separate_writes;

static int note_read(void)
{
    return ++separate_reads;
}

static int note_write(void)
{
    return ++separate_writes;
}

int separate_sum(void)
{
    return note_read() + note_write();
}
