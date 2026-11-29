#define MAKE_TAG() [] { struct Tag { int id; }; return Tag{1}.id; }()

int first_id()
{
    return MAKE_TAG();
}

int second_id()
{
    return MAKE_TAG();
}
