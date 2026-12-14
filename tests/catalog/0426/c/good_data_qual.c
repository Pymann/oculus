int qual_read(int value)
{
    return *(const volatile int *)&value;
}
