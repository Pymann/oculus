// OC-0098: helpers that change only their own copies have no persistent side
// effect, also when they write the copy through a reference or operator[]
// (seen in AIML: `!filter.empty() && !icontains(cls, filter)`).
#include <cctype>
#include <cstddef>
#include <stdexcept>
#include <string>

static bool icontains(const std::string &hay, const std::string &needle) {
    std::string low = hay;
    std::string part = needle;
    for (char &chr : low) {
        chr = static_cast<char>(std::tolower(static_cast<unsigned char>(chr)));
    }
    for (std::size_t idx = 0; idx < part.size(); ++idx) {
        part[idx] = static_cast<char>(std::tolower(static_cast<unsigned char>(part[idx])));
    }
    return low.find(part) != std::string::npos;
}

bool matches(const std::string &filter, const std::string &name) {
    return filter.empty() || icontains(name, filter);
}

// Const member functions that throw on bad input or fill a mutable cache
// (yaml-cpp's Node::IsSequence() and Node::size()) change nothing the caller sees.
class Data {
  public:
    std::size_t size() const {
        if (dirty_) {
            cached_ = 3;
            dirty_ = false;
        }
        return cached_;
    }

  private:
    mutable std::size_t cached_ = 0;
    mutable bool dirty_ = true;
};

class Node {
  public:
    bool is_sequence() const { return kind() == 2; }
    int kind() const {
        if (!valid_) {
            throw std::runtime_error("invalid node");
        }
        return kind_;
    }
    std::size_t size() const { return data_.size(); }

  private:
    bool valid_ = true;
    int kind_ = 2;
    Data data_;
};

bool is_pair(const std::string &operation, const Node &node) {
    return (operation == "call") && node.is_sequence() && (node.size() == 2U);
}
