// A C++ library outside the project, included as a system header.
#ifndef TEXTLIB_H
#define TEXTLIB_H
namespace textlib {
class Buffer {
public:
    int append(int value) { total_ += value; return total_; }
private:
    int total_ = 0;
};
int flush_all();
}
#endif
