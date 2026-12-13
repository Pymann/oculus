int xfile_scale(int value);

void scaled_twice(int value)
{
    int first = xfile_scale(value);
    int second = xfile_scale(first);
    second -= first;
}
