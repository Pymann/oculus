static const int branch_mode = 1;

int branch_switch_mode(int force)
{
    if (force != 0) {
        *(int *)&branch_mode = 2;
    } else {
        return 0;
    }
    return 1;
}
