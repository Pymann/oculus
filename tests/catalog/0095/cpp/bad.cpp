int plain_pair(int *index, const int *items)
{
    return items[++*index] + items[*index];
}
