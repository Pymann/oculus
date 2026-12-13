class Reader {
public:
    int skip_comments(const char *const *lines, int count) const
    {
        int kept = 0;
        int index = 0;
        while (index < count) {
            const char *line = lines[index];
            index++;
            if (line[0] == marker_) {
                continue;
            }
            kept++;
        }
        return kept;
    }

private:
    char marker_ = '#';
};

int method_kept(const char *const *lines, int count)
{
    return Reader().skip_comments(lines, count);
}
