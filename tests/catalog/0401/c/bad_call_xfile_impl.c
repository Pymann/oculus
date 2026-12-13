int *xfile_state(void)
{
    static int state = 0;
    return &state;
}
