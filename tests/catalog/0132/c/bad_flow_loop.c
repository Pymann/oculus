int loop_count(void)
{
    int source[8] = { 0 };
    int target[8] = { 0 };
    int count = 0;
    for (const int *item = source; item < target + 8; item++) {   /* bound of the wrong array */
        count++;
        if (count == 8) {
            break;
        }
    }
    return count;
}
