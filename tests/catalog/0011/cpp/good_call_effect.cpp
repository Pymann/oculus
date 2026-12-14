#include <iostream>
#include <vector>

void effect_print(std::vector<int> &items, int value)
{
    std::cout << value;          // overloaded operator with an effect
    items.push_back(value);
    items.clear();
}
