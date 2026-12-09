// OC-0098: a lambda that calls a lambda of its own, which writes only its own
// copy of the argument, has no persistent side effect (line 12 is not
// reported). Inserting into a set the caller passed in is one (line 13).
#include <cctype>
#include <set>
#include <string>

int filter_hits(const std::string &site, const std::string &filter, std::set<std::string> &seen) {
    auto contains = [](const std::string &hay, const std::string &needle) -> bool {
        auto lower = [](std::string text) { for (char &chr : text) { chr = static_cast<char>(std::tolower(static_cast<unsigned char>(chr))); } return text; };
        return lower(hay).find(lower(needle)) != std::string::npos; };
    int hits = (!filter.empty() && contains(site, filter)) ? 1 : 0;
    if (!filter.empty() && seen.insert(site).second) { hits += 2; }
    return hits;
}
