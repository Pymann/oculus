#include <string>
#include <vector>

class Catalog {
public:
    Catalog() {}
    std::size_t size() const { return names_.size() + ids_.size(); }
private:
    std::string title_;
    std::vector<std::string> names_;
    std::vector<int> ids_;
};
