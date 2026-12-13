int flag_first_even(const int *items, int count)
{
    bool found = false;
    int result = -1;
    for (int index = 0; (index < count) && !found; index++) {
        if (items[index] % 2 != 0) {
            continue;
        }
        result = items[index];
        found = true;
    }
    return result;
}
