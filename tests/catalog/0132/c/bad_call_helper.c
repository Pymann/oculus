static int precedes(const char *left, const char *right)
{
    return left <= right;
}

int helper_order(void)
{
    char name[8] = "abc";
    char path[8] = "def";
    return precedes(name, path);
}
