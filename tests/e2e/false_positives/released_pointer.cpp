#include <memory>

struct Node {
    int value = 0;
};

struct Leaf : Node {};

void keep(std::shared_ptr<void> &slot, std::unique_ptr<Leaf> &&leaf) {
    std::unique_ptr<Node> base(static_cast<Node *>(leaf.release()));
    slot = std::shared_ptr<void>(base.release(), [](void *ptr) { delete static_cast<Node *>(ptr); });
}

void wrap(std::unique_ptr<Node> &slot) {
    Node *raw = new Node();
    slot.reset(raw);
}
