#include <memory>
#include <set>
// OC-0098: a project function defined in another unit counts as a side effect
// only when the call visibly changes something (a non-const member function
// of the object, an argument passed for writing); key_down only reads.
int key_down(const char *name);
int consume(int *budget);
struct Parser {
    bool advance();
    bool peek() const;
    bool step(bool ready) { return ready && advance(); }
    bool look(bool ready) { return ready && peek(); }
};
bool keys() { return key_down("a") || key_down("b"); }
bool spend(bool ok, int *budget) { return ok && consume(budget); }

bool remember(std::shared_ptr<std::set<int>> seen, int key, bool skip) {
    return skip || seen->insert(key).second;
}
