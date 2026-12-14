int branch_step(int forward)
{
    int position = 10;
    int *cursor = &position;
    if (forward != 0) {
        cursor = cursor + 2;
    }
    return (cursor == &position) ? *cursor : 0;
}
