#include <set>
#include <string>

struct LoggedLess {
    static int calls;

    bool operator()(const std::string &left, const std::string &right) const
    {
        ++calls;
        return left < right;
    }
};

int LoggedLess::calls = 0;

std::size_t set_distinct(const std::string *names, int count)
{
    std::set<std::string, LoggedLess> unique(names, names + count);
    return unique.size();
}
