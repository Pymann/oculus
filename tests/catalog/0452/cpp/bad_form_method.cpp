#include <ctime>

class Appointment {
public:
    Appointment(int year, int month, int day) : when_()
    {
        when_.tm_year = year - 1900;
        when_.tm_mon = month - 1;
        when_.tm_mday = day;
    }
    const char *text() const { return std::asctime(&when_); }
private:
    std::tm when_;
};

const char *method_text(int year, int month, int day)
{
    const Appointment item(year, month, day);
    return item.text();
}
