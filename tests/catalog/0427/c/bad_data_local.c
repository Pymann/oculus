int local_resize(int request)
{
    const int size = 16;
    int *writable = (int *)&size;
    *writable = request;
    return size;
}
