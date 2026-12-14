/* the guard lets index == 4 through */
int early_get(int index)
{
    int values[4] = { 1, 2, 3, 4 };
    if ((index < 0) || (index > 4)) {
        return 0;
    }
    return values[index];
}
