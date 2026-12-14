int compute(int input);

int branch_mode(int input, int fast)
{
    int mode = compute(input);
    if (fast) {
        mode = 1;
    } else {
        mode = 2;
    }
    return mode;
}
