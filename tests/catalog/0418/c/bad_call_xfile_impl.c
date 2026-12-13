static int xfile_hits;

int xfile_lookup(int value)
{
    xfile_hits++;
    return value + 1;
}
