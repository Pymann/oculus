int plain_pair(int *index, const int *items)
{
    int first = items[*index];
    ++*index;
    return first + items[*index];
}
