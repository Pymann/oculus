#include <string>

class Document {
public:
    const std::string &title() { return title_; }
    void retitle(const std::string &title) { title_ = title; }
private:
    std::string title_;
};
