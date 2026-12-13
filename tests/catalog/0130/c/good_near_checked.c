int checked_get(unsigned int index)
{
    static const int values[4] = { 1, 2, 3, 4 };
    if (index < 4U) {
        return values[index];
    }
    return -1;
}
