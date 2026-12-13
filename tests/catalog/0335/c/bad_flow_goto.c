int goto_checked(int value)
{
    int *result;
    {
        int doubled = value * 2;
        result = &doubled;
        if (doubled < 0) {
            goto out;
        }
    }
    return 0;
out:
    return *result;
}
