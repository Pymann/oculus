struct union_pair {
    int first;
    int second;
};

union union_view {
    struct union_pair pair;
    struct {
        int pad;
        struct union_pair pair;
    } shifted;
};

void union_shift(union union_view *view)
{
    view->shifted.pair = view->pair;
}
