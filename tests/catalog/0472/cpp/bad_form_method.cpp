class Label {
public:
    Label() : text_(const_cast<char *>("untitled")) {}
    void capitalise() { text_[0] = 'U'; }

private:
    char *text_;
};

void method_use_label()
{
    Label label;
    label.capitalise();
}
