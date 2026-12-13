#include <string>

class Label {
public:
    explicit Label(std::string text) : text_(std::move(text)) {}
    const std::string &text() const { return text_; }
    Label &append(const std::string &more)
    {
        text_ += more;
        return *this;
    }

private:
    std::string text_;
};
