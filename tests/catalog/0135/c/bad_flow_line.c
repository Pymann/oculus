struct line_pair {
    int first;
    int second;
};

struct line_pair *line_make_pair(int first, int second)
{
    struct line_pair pair;
    pair.first = first;
    pair.second = second;
    return &pair;
}
