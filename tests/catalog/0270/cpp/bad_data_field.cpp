#include <string>

struct Person {
    std::string name;
    int age = 0;
};

const std::string &field_name_of(const Person &person)
{
    return person.name;
}
