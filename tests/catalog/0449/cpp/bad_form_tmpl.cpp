#include <cstdlib>

template <typename T>
T *tmpl_create()
{
    T *object = static_cast<T *>(std::malloc(sizeof(T *)));
    return object;
}

struct Matrix {
    double cells[16];
};

Matrix *tmpl_new_matrix()
{
    return tmpl_create<Matrix>();
}
