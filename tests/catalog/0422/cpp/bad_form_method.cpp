#include <cstddef>

class MethodTable {
public:
    int *find(int key)
    {
        for (std::size_t index = 0; index < 8; ++index) {
            if (keys_[index] == key) {
                return &values_[index];
            }
        }
        return nullptr;
    }

    void bump(int key)
    {
        int *value = find(key);
        *value += 1;
    }

private:
    int keys_[8] = {};
    int values_[8] = {};
};

void method_bump(MethodTable &table, int key)
{
    table.bump(key);
}
