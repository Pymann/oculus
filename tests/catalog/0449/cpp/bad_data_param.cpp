#include <cstdlib>

namespace store {

struct Record {
    long id;
    double weight;
    char tag[8];
};

bool param_make(Record **result)
{
    *result = static_cast<Record *>(std::malloc(sizeof result));
    return *result != nullptr;
}

}  // namespace store
