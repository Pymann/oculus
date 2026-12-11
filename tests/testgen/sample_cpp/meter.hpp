// Sample for `oculus testgen` (doc/testgen.md): C++ basics, namespaces,
// overloads, references, a class with a constructor, exceptions.
#ifndef METER_HPP
#define METER_HPP

namespace meter {

enum class Unit { volt, ampere, watt };

struct Reading {
    int raw;
    Unit unit;
};

// An interface the code under test only calls: a test gives it a fake.
class Sensor {
public:
    virtual ~Sensor() = default;
    virtual bool ready() const = 0;
    virtual int read(int channel) const = 0;
};

int poll(const Sensor &sensor, int channel);

namespace hal {
int read_adc(int channel);   // defined by the target, stubbed in tests
}

int clamp(int value, int low, int high);
double clamp(double value, double low, double high);

void scale(int &value, int factor);
int sum(const int &left, const int &right);
int convert(const Reading &reading);
void normalize(Reading &reading);

class Gauge {
public:
    Gauge(int low, int high);
    int read(int raw) const;
    bool push(int sample);
    int count() const { return used_; }
    static int span(int low, int high);
    int sample(int channel);

private:
    int low_;
    int high_;
    int used_ = 0;
};

// throws std::invalid_argument for den == 0, std::overflow_error for INT_MIN / -1
int checked_div(int num, int den);

} // namespace meter

#endif
