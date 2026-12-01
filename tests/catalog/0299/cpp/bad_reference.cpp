#include <string>

template <typename T>
void show(const T &value) { (void)value; }

void show(const std::string &text) { (void)text; }

void use(const std::string &name) { show(name); }
