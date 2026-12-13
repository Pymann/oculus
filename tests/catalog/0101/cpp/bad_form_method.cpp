class Line {
public:
    int columns(const char *text, int length) const
    {
        int width = 0;
        for (int index = 0; index < length; index++) {
            if (text[index] == '\t') {
                width += tab_;
                ++index;
            }
            width++;
        }
        return width;
    }

private:
    int tab_ = 4;
};

int method_columns(const char *text, int length)
{
    return Line().columns(text, length);
}
