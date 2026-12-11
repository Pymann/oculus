// Sample for `oculus testgen` (doc/testgen.md): smart pointers, std::optional,
// std::map, unions and pointers to pointers.
#ifndef HOLDERS_HPP
#define HOLDERS_HPP

#include <map>
#include <memory>
#include <optional>
#include <string>

namespace holders {

struct Config {
    int limit;
    bool strict;
};

union Value {
    int whole;
    float part;
};

int limit_of(const std::unique_ptr<Config> &config);
int take(std::unique_ptr<Config> config);
int shared_count(std::shared_ptr<int> value);
std::unique_ptr<Config> make_config(int limit);
int or_default(std::optional<int> value, int fallback);
std::optional<int> parse_digit(char ch);
int lookup(const std::map<int, int> &table, int key);
int setting(const std::map<std::string, int> &settings);
void forget(std::map<int, int> &table, int key);
int whole_of(Value value);
int first_word(const char **words);
int make_name(char **out, int kind);
int blob_size(const void *data, int size);

} // namespace holders

#endif
