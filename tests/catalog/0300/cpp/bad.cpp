struct Found {
    int index;
};

int find(const int *values, int count, int wanted)
{
    try {
        for (int i = 0; i < count; ++i) {
            if (values[i] == wanted) {
                throw Found{i};   /* leaves the loop */
            }
        }
    } catch (const Found &found) {
        return found.index;
    }
    return -1;
}
