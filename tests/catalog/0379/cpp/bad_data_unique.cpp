#include <memory>
#include <utility>

struct Node {
    int value = 0;
};

int unique_hand_over(std::unique_ptr<Node> &owner, std::unique_ptr<Node> node)
{
    owner = std::move(node);
    return node->value;
}
