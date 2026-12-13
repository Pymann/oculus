#define PER_PAGE(count, size) ((count) / (size))

int macro_pages(int count)
{
    return PER_PAGE(count, 0);
}
