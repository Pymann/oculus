#define MAX(a, b) (((a) > (b)) ? (a) : (b))

int biggest(const int *items, int *index)
{
    return MAX(items[(*index)++], 0);
}
