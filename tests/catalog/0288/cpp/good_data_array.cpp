struct Matrix {
    Matrix() = default;
    Matrix(const Matrix &other) : rows(other.rows) {
        for (int index = 0; index < 4; ++index) {
            cells[index] = other.cells[index];   // the new object's own member
        }
    }
    int rows = 0;
    int cells[4] = {};
};
