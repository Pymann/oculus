#include "primary.hpp"
#include <cstddef>
#include <functional>

namespace example {

struct Key { int id; };

template <>
struct Traits<Key> { static constexpr bool special = true; };

}  // namespace example

template <>
struct std::hash<example::Key> {
    std::size_t operator()(const example::Key &key) const noexcept { return static_cast<std::size_t>(key.id); }
};
