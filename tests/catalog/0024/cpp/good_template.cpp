#include <vector>

namespace example {

struct Item {
    int id;
};

using Items = std::vector<::example::Item>;   // '<' followed by '::', not a digraph

}  // namespace example
