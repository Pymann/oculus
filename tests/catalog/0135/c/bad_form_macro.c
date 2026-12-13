#define ADDRESS_OF(object) (&(object))

float *macro_peak(const float *samples, int count)
{
    float peak = 0.0F;
    for (int index = 0; index < count; index++) {
        if (samples[index] > peak) {
            peak = samples[index];
        }
    }
    return ADDRESS_OF(peak);
}
