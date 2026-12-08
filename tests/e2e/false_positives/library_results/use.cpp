// OC-0126: only the C++ standard library is judged by [[nodiscard]]; the
// results of other C++ libraries count like the project's own (lines 11, 12).
#include <vector>
#include <textlib.h>

int use_results() {
    std::vector<int> values{1, 2, 3};
    values.erase(values.begin());
    values.insert(values.end(), 4);
    textlib::Buffer buffer;
    buffer.append(3);
    textlib::flush_all();
    return static_cast<int>(values.size());
}
