// OC-0237: the program looks its runtime up by names it builds, as a JIT does:
// rt_regex_match, rt_regex_split_fill and rt_list_handle_incref have callers the
// source does not show.  rt_never_called matches no built name.
#include <cstddef>
#include <string>

static std::size_t lookup(const std::string &symbol) { return symbol.size(); }

int main(int argc, char **argv) {
    const std::string kind = argc > 1 ? argv[1] : "list";
    std::size_t total = lookup(std::string("rt_regex_") + "match");
    total += lookup(std::string("rt_regex_") + kind + "_fill");
    total += lookup("rt_" + kind + "_handle_incref");
    return static_cast<int>(total % 2U);
}
