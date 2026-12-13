struct field_vector {
    float first;
    float second;
};

int field_first_bits(struct field_vector vector)
{
    return *(int *)&vector;
}
