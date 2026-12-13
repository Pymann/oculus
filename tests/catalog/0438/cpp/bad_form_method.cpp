#include <cmath>

class Sensor {
public:
    double decibel() const
    {
        return 20.0 * std::log10(reading_);
    }

private:
    double reading_ = 0.0;
};

double method_decibel(const Sensor &sensor)
{
    return sensor.decibel();
}
