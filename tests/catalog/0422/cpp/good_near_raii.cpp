#include <memory>
#include <string>

struct Config {
    std::string name;
};

std::size_t raii_name_length()
{
    std::unique_ptr<Config> config = std::make_unique<Config>();
    config->name = "default";
    return config->name.size();
}
