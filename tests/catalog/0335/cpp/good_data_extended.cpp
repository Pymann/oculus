#include <string>

std::size_t extended_length(const std::string &name)
{
    const std::string &label = name + ".txt";   // binding to a reference extends the temporary
    return label.size();
}
