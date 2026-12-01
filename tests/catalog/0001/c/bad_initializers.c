static int table[1] = {1, 2};

const char *first(const char *const *names)
{
    char *name = names[0];   /* discards const */
    return name + table[0];
}
