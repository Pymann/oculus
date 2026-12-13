int ternary_take(int *count)
{
    return (++*count > 3) ? *count : 0;
}
