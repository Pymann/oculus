#include <cstring>

class Label {
public:
    void reset() { std::strcpy(text_, "undefined"); }
    const char *text() const { return text_; }

private:
    char text_[8] = {};
};

const char *method_use()
{
    static Label label;
    label.reset();
    return label.text();
}
