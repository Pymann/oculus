int pair(int *index, const int *items)
{
    int first = items[*index];
    (*index)++;
    return first + items[*index];
}

int sequenced(int *count)
{
    return ((*count)++ > 0) && (*count < 10);
}
