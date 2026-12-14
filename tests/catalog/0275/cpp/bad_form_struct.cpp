struct Range {
    int low = 0;
    int high = 0;
    bool contains(int value) { return value >= low && value <= high; }
};
