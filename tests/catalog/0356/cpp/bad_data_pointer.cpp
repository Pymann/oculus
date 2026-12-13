class Node {
public:
    explicit Node(int key) : key_(key) {}
    Node *next() const { return next_; }
    int key() const { return key_; }
private:
    int key_;
    Node *next_;
};
