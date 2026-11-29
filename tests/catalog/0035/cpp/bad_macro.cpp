#define AS_TAG(x) [&] { using Tag = int; return static_cast<Tag>(x); }()

int first_tag(int value)
{
    return AS_TAG(value);
}

int second_tag(int value)
{
    return AS_TAG(value);
}
