static const int branch_timeout = 30;

void branch_configure(int fast)
{
    int *writable = (int *)&branch_timeout;
    if (fast) {
        *writable = 5;
    }
}
