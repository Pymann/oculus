int add(int left, int right);

int add(const int left, const int right)   /* top-level const is not part of the type */
{
    return left + right;
}
