/* a single object counts as an array of one element: begin and one-past end */
int onepast_sum(void)
{
    int value = 5;
    int sum = 0;
    const int *item;
    for (item = &value; item != &value + 1; ++item) {
        sum += *item;
    }
    return sum;
}
