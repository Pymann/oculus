#include "holders.hpp"

namespace holders {

int limit_of(const std::unique_ptr<Config> &config)
{
    if (!config) {
        return -1;
    }
    return config->strict ? config->limit : config->limit + 10;
}

int take(std::unique_ptr<Config> config)
{
    if (config == nullptr) {
        return 0;
    }
    return config->limit > 100 ? 100 : config->limit;
}

int shared_count(std::shared_ptr<int> value)
{
    if (!value) {
        return -1;
    }
    return *value > 0 ? static_cast<int>(value.use_count()) : 0;
}

std::unique_ptr<Config> make_config(int limit)
{
    if (limit < 0) {
        return nullptr;
    }
    return std::make_unique<Config>(Config{limit, limit > 50});
}

int or_default(std::optional<int> value, int fallback)
{
    return value.has_value() ? *value : fallback;
}

std::optional<int> parse_digit(char ch)
{
    if (ch < '0' || ch > '9') {
        return std::nullopt;
    }
    return ch - '0';
}

int lookup(const std::map<int, int> &table, int key)
{
    auto found = table.find(key);
    return found == table.end() ? -1 : found->second;
}

int setting(const std::map<std::string, int> &settings)
{
    auto found = settings.find("speed");
    return found == settings.end() ? 0 : found->second;
}

void forget(std::map<int, int> &table, int key)
{
    table.erase(key);
}

int whole_of(Value value)
{
    return value.whole < 0 ? 0 : value.whole;
}

int first_word(const char **words)
{
    if (words == nullptr || words[0] == nullptr) {
        return -1;
    }
    return words[0][0] == '\0' ? 0 : 1;
}

int make_name(char **out, int kind)
{
    static char volt[] = "volt";
    if (out == nullptr) {
        return -1;
    }
    *out = kind == 1 ? volt : nullptr;
    return kind == 1 ? 0 : 1;
}

int blob_size(const void *data, int size)
{
    if (data == nullptr) {
        return 0;
    }
    return size < 0 ? 0 : size;
}

// a map to strings: one key and one value text each
int alias_length(const std::map<std::string, std::string> &aliases)
{
    auto found = aliases.find("name");
    return found == aliases.end() ? -1 : static_cast<int>(found->second.size());
}

} // namespace holders
