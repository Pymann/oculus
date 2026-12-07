// OC-0275: a member function that changes what the object owns through a
// std::unique_ptr member changes the object; a reader of a plain member is
// reported.
#include <memory>
#include <vector>

struct Program {
    std::vector<int> declarations;
};

class Builder {
public:
    void add(int node);
    int count() { return added; }
private:
    std::unique_ptr<Program> program;
    int added = 0;
};

void Builder::add(int node)
{
    if (program) {
        program->declarations.push_back(node);
    }
}
