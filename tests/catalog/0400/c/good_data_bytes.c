int bytes_good_mean(int count)
{
    double mean = 0.0;
    if ((count > 0) && (count <= 256)) {
        double samples[count];
        int index;
        for (index = 0; index < count; index++) {
            samples[index] = (double)index;
            mean += samples[index];
        }
        mean /= (double)count;
    }
    return (int)mean;
}
