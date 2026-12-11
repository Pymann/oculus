#include "meter.hpp"

#include <climits>
#include <stdexcept>

namespace meter {

int clamp(int value, int low, int high)
{
    if (value < low) {
        return low;
    }
    return value > high ? high : value;
}

double clamp(double value, double low, double high)
{
    if (value < low) {
        return low;
    }
    return value > high ? high : value;
}

void scale(int &value, int factor)
{
    if (factor == 0) {
        value = 0;
        return;
    }
    value = value * factor;
}

int sum(const int &left, const int &right)
{
    return left + right;
}

int convert(const Reading &reading)
{
    switch (reading.unit) {
    case Unit::volt:
        return reading.raw * 10;
    case Unit::ampere:
        return reading.raw * 2;
    default:
        return -1;
    }
}

void normalize(Reading &reading)
{
    if (reading.raw < 0) {
        reading.raw = 0;
    }
    if (reading.unit == Unit::watt) {
        reading.unit = Unit::volt;
    }
}

int poll(const Sensor &sensor, int channel)
{
    if (!sensor.ready()) {
        return -1;
    }
    int value = sensor.read(channel);
    return value > 100 ? 100 : value;
}

Gauge::Gauge(int low, int high) : low_(low), high_(high)
{
}

int Gauge::read(int raw) const
{
    if (raw < low_) {
        return -1;
    }
    if (raw > high_) {
        return 1;
    }
    return 0;
}

bool Gauge::push(int sample)
{
    if (used_ >= 16 || sample < low_) {
        return false;
    }
    used_++;
    return true;
}

int Gauge::span(int low, int high)
{
    return high > low ? high - low : 0;
}

int Gauge::sample(int channel)
{
    int raw = hal::read_adc(channel);
    if (raw < 0) {
        return -1;
    }
    return push(raw) ? read(raw) : 2;
}

int checked_div(int num, int den)
{
    if (den == 0) {
        throw std::invalid_argument("den");
    }
    if (num == INT_MIN && den == -1) {
        throw std::overflow_error("num / den");
    }
    return num / den;
}

} // namespace meter
