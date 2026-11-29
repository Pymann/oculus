void mirror(int *items, int count)
{
    for (int left = 0, right = count - 1; left < right; left++, right--) {
        int keep = items[left];
        items[left] = items[right];
        items[right] = keep;
    }
}
