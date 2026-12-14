#include <stdexcept>
#include <string>

bool stoi_level(const std::string &text, int &level)
{
    try {
        std::size_t used = 0U;
        level = std::stoi(text, &used, 10);
        return used == text.size();
    } catch (const std::invalid_argument &) {
        return false;
    } catch (const std::out_of_range &) {
        return false;
    }
}
