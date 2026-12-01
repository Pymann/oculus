int pair(int *index, const int *items)
{
    return items[(*index)++] + items[*index];
}
