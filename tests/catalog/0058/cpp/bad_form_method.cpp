#include <string>

class Report {
public:
    std::size_t width(std::string &title) const
    {
        return title.size() + margin_;
    }
private:
    std::size_t margin_ = 2;
};
