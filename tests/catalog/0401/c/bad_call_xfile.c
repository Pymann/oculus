int *xfile_state(void);

int xfile_peek(void)
{
    int *state = xfile_state();
    return state[3];
}
