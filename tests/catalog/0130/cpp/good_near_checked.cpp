class Table {
public:
    int get(unsigned int index) const
    {
        return (index < 4U) ? cells_[index] : -1;
    }

private:
    int cells_[4] = { 1, 2, 3, 4 };
};

int checked_use(unsigned int index)
{
    return Table().get(index);
}
