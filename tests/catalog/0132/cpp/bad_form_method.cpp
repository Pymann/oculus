class Node {
public:
    bool before(const Node &other) const { return this < &other; }
};

bool method_use()
{
    Node left;
    Node right;
    return left.before(right);
}
