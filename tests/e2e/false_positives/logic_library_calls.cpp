// OC-0098: calls of the standard library are judged by what they may change
// (their object and the arguments they take by non-const reference), and a
// function that only writes an output parameter the caller owns has no
// persistent side effect.  The last condition writes a global and is reported.
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <system_error>

namespace {

struct Context {
    std::map<std::string, int> classes;
    std::string space;

    std::string qualify(const std::string &name) const { return space.empty() ? name : space + "." + name; }
};

bool parse_number(const std::string &text, int &out) {
    std::stringstream stream(text);
    stream >> std::noskipws >> out;
    return !stream.fail();
}

bool is_number(const std::string &text) {
    int value = 0;
    return parse_number(text, value);
}

int g_parsed = 0;

bool parse_into_global(const std::string &text) { return parse_number(text, g_parsed); }

}  // namespace

bool known(const Context &ctx, const std::string &name) {
    return !name.empty() && (ctx.classes.count(name) != 0 || ctx.classes.count(ctx.qualify(name)) != 0);
}

bool digits(const std::string &text) { return !text.empty() && std::all_of(text.begin(), text.end(), ::isdigit); }

bool present(const std::filesystem::path &path) {
    std::error_code error;
    return !path.empty() && std::filesystem::exists(path, error);
}

bool numeric(const std::string &text) { return !text.empty() && is_number(text); }

bool stored(const std::string &text) { return !text.empty() && parse_into_global(text); }
