// Sample for testgen (tests/testgen/run_testgen.sh): a pointer to a class the
// harness cannot build, which the functions test for null.
#include "node.hpp"

int node_id(const Node *node)
{
    if (node == nullptr) {
        return -1;
    }
    return node->id();
}

int node_depth(const Node *node, int limit)
{
    return node != nullptr && limit > 0 ? 1 : 0;
}
