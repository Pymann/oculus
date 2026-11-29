#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define NEGATE(a) (-(a))

int biggest(const int *items, int *index)
{
    int item = items[*index];
    (*index)++;
    return MAX(item, 0) + NEGATE((*index)++);   /* NEGATE uses its parameter once */
}
