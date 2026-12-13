static const int checked_fixed = 1;
static int checked_free = 2;

void checked_store(int pick_fixed, int value)
{
    const int *view = pick_fixed ? &checked_fixed : &checked_free;
    if (view == &checked_free) {
        *(int *)view = value;
    }
}
