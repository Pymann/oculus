class Position {
public:
    void copy_to(int *row, int *column) {
        *row = row_;
        *column = column_;
    }
    void move(int row, int column) { row_ = row; column_ = column; }
private:
    int row_ = 0;
    int column_ = 0;
};
