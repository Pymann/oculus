#ifndef NODE_HPP
#define NODE_HPP

// Only subclasses make nodes: no public constructor.
class Node {
public:
    virtual ~Node() = default;
    int id() const { return id_; }

protected:
    explicit Node(int id) : id_(id) {}

private:
    int id_;
};

int node_id(const Node *node);
int node_depth(const Node *node, int limit);

#endif
