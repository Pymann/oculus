class Title {
public:
    void capitalise() { text_[0] = 'U'; }

private:
    char text_[16] = "untitled";
};

void method_use_title()
{
    Title title;
    title.capitalise();
}
