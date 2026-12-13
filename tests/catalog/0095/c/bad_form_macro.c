#define NEXT(position) (++(position))

int macro_pair(const int *items, int position)
{
    return items[NEXT(position)] + items[position];
}
