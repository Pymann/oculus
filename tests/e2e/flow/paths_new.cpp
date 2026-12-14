// Memory from a new expression and the functions that release it.
#include <cstdlib>
#include <new>

struct Cell {
    int value;
};

static void drop(Cell *cell) {
    delete cell;
}

// memory from new goes to free
int new_then_free(int value) {
    Cell *cell = new Cell{value};
    const int result = cell->value;
    std::free(cell);
    return result;
}

// through a second pointer
void copy_then_free() {
    int *first = new int(3);
    int *second = first;
    std::free(second);
}

// released with delete: nothing to report
int new_then_delete(int value) {
    Cell *cell = new Cell{value};
    const int result = cell->value;
    delete cell;
    return result;
}

// a helper of the project deletes it: nothing to report
void new_then_drop() {
    Cell *cell = new Cell{1};
    drop(cell);
}

// new that may return null is tested, memory from malloc is freed: nothing to report
void other_sources() {
    Cell *maybe = new (std::nothrow) Cell{2};
    if (maybe != nullptr) {
        delete maybe;
    }
    void *block = std::malloc(8);
    std::free(block);
}
