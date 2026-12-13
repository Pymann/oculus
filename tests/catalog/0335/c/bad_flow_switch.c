int switch_weight(int kind)
{
    const int *weight;
    int unknown = 0;
    switch (kind) {
    case 1: {
        int light = 10;
        weight = &light;
        break;
    }
    default:
        weight = &unknown;
        break;
    }
    return *weight;
}
