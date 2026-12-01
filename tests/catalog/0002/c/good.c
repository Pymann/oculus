static inline int max_int(int left, int right)
{
    return left > right ? left : right;
}

int pick(int left, int right)
{
    return max_int(left, right);
}
