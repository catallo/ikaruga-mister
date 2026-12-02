/* rand.c: the game's random numbers */

extern unsigned long rand_seed;

/* 8C079524 */
void rand_seed_set(unsigned long seed)
{
    rand_seed = seed;
}

/* 8C079530 */
unsigned short rand16(void)
{
    unsigned long t = rand_seed * 4 + 2;

    return rand_seed = (t * (t + 1)) >> 2;
}

/* 8C07954C: -1 to 1 */
float rand_f(void)
{
    unsigned long r = rand16();

    return (float)r * (2.0f / 65535.0f) - 1.0f;
}
