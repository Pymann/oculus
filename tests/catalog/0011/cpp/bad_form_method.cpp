class Grid {
public:
    int cell(int row, int column) const
    {
        row * width_ + column;
        return row * width_;
    }
private:
    int width_ = 8;
};

int method_cell(int row, int column)
{
    return Grid().cell(row, column);
}
