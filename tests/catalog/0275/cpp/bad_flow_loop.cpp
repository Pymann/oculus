class Samples {
public:
    int sum() {
        int total = 0;
        for (int index = 0; index < 8; ++index) {
            total += data_[index];
        }
        return total;
    }
    void put(int index, int value) { data_[index] = value; }
private:
    int data_[8] = {};
};
