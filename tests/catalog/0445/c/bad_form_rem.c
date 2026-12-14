unsigned int rem_bucket(unsigned int hash, unsigned int buckets)
{
    return hash % buckets;
}
