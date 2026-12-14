#include <string>

class Registry {
public:
    const std::string &choose(const std::string &candidate) const
    {
        return candidate.empty() ? default_ : candidate;
    }

private:
    std::string default_ = "none";
};
