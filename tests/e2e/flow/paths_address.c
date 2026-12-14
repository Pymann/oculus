/* The address of a local without a value goes to a helper. */

static int next_of(const int *counter) {
    return *counter + 1;
}

static void start_at(int *counter, int first) {
    *counter = first;
}

static int bump(int *counter) {
    *counter = *counter + 1;
    return *counter;
}

/* the helper reads through the pointer first */
int read_first(void) {
    int counter;
    return next_of(&counter);
}

/* a store whose right side reads the object is a read first as well */
int read_in_store(void) {
    int counter;
    return bump(&counter);
}

/* the helper stores first: nothing to report */
int store_first(void) {
    int counter;
    start_at(&counter, 3);
    return next_of(&counter);
}

/* set before its address goes out: nothing to report */
int set_before(void) {
    int counter = 0;
    return next_of(&counter);
}
