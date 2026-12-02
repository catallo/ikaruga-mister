/* path.c: paths and their splines */
#include "path.h"

/* 8C0797E8: the steps between the keys' distances (allocated) */
Float *spline_steps(Uint32 n, Float *t)
{
    Float *h;
    Uint32 i;

    h = syMalloc(n * sizeof(Float));
    if (h == 0) return 0;
    for (i = 0; i < n - 1; i++) h[i] = t[i + 1] - t[i];
    return h;
}

/* 8C079888: the slope of each span; ystep and dstep are the byte steps of y and d */
void spline_slopes(Uint32 n, Float *h, Float *y, Uint32 ystep, Float *d, Uint32 dstep)
{
    Uint32 i;

    ystep /= sizeof(Float);
    dstep /= sizeof(Float);
    for (i = 0; i < n - 1; i++)
        d[i * dstep] = (y[(i + 1) * ystep] - y[i * ystep]) / h[i];
    d[i * dstep] = 0.0f;
}

/* 8C079900: a natural cubic spline's second derivatives m, for y over t (h: spline_steps); -1 without memory */
Sint32 spline_solve(Uint32 n, Float *t, Float *h, Float *y, Uint32 ystep, Float *m, Uint32 mstep)
{
    Float *w;
    Uint32 i;

    w = syMalloc(n * sizeof(Float));
    if (w == 0) return -1;
    ystep /= sizeof(Float);
    mstep /= sizeof(Float);
    m[0] = 0.0f;
    m[(n - 1) * mstep] = 0.0f;
    for (i = 0; i < n - 1; i++)
        w[i + 1] = (y[(i + 1) * ystep] - y[i * ystep]) / h[i];
    m[mstep] = w[2] - w[1];
    w[1] = (t[2] - t[0]) * 2.0f;
    for (i = 1; i < n - 2; i++) {
        m[(i + 1) * mstep] = w[i + 2] - w[i + 1] - h[i] * m[i * mstep] / w[i];
        w[i + 1] = (t[i + 2] - t[i]) * 2.0f - h[i] * h[i] / w[i];
    }
    m[(n - 2) * mstep] -= h[n - 2] * m[(n - 1) * mstep];
    for (i = n - 2; i > 0; i--)
        m[i * mstep] = (m[i * mstep] - h[i] * m[(i + 1) * mstep]) / w[i];
    syFree(w);
    return 0;
}

/* 8C079B10 */
void path_free(Path *p)
{
    syFree(p->t);
    syFree(p->coef);
    syFree(p);
}

/* 8C079B34: a path from its keys (which stay where they are); 0 without memory. As the game has it, a failed
   spline_solve frees the path and goes on. */
Path *path_open(PathKey *keys)
{
    Uint32 n, i, c;
    Float *t, *h;
    PathCoef *coef;
    Path *p;
    Float len, dx, dy, dz;

    n = 0;
    while (!(keys[n++].flags & 0x80)) ;
    t = syMalloc(n * sizeof(Float));
    if (t == 0) return 0;
    coef = syMalloc(n * sizeof(PathCoef));
    if (coef == 0) {
        syFree(t);
        return 0;
    }
    p = syMalloc(sizeof(Path));
    if (p == 0) {
        syFree(t);
        syFree(coef);
        return 0;
    }
    p->n = n;
    p->t = t;
    p->keys = keys;
    p->coef = coef;
    len = 0.0f;
    t[0] = 0.0f;
    for (i = 1; i < n; i++) {
        dx = keys[i].v[0] - keys[i - 1].v[0];
        dy = keys[i].v[1] - keys[i - 1].v[1];
        dz = keys[i].v[2] - keys[i - 1].v[2];
        len += __sqrtf(dx * dx + dy * dy + dz * dz);
        t[i] = len;
    }
    p->length = len;
    h = spline_steps(n, t);
    if (h == 0) {
        path_free(p);
        return 0;
    }
    for (c = 0; c < PATH_CHANNELS; c++)
        spline_slopes(n, h, &keys->v[c], sizeof(PathKey), &coef->c[c].slope, sizeof(PathCoef));
    if (n > 2) {
        for (c = 0; c < PATH_CHANNELS; c++) {
            if (spline_solve(n, t, h, &keys->v[c], sizeof(PathKey), &coef->c[c].m, sizeof(PathCoef)) < 0) {
                syFree(h);
                path_free(p);
            }
        }
    }
    syFree(h);
    return p;
}

/* one channel at distance d into span i of length h: the spline (Okumura's) if the key's flag says so, else
   the line */
#define PATH_CHANNEL(ch) \
    ((p->keys[i].flags & (1 << (ch))) \
        ? (((coef[i + 1].c[ch].m - coef[i].c[ch].m) * d / h + coef[i].c[ch].m * 3.0f) * d + \
           ((keys[i + 1].v[ch] - keys[i].v[ch]) / h - (coef[i].c[ch].m * 2.0f + coef[i + 1].c[ch].m) * h)) * d + \
          keys[i].v[ch] \
        : coef[i].c[ch].slope * d + keys[i].v[ch])

/* 8C079E80: the path at distance t: the position, the three angles and the seventh number, each if asked for */
void path_eval(Path *p, Float t, NJS_POINT3 *pos, Angle *ang, Sint32 *extra)
{
    Uint32 i, j, k;
    Float d, h;
    PathKey *keys;
    PathCoef *coef;

    i = 0;
    j = p->n - 1;
    while (i < j) {
        k = (i + j) / 2;
        if (p->t[k] < t) i = k + 1; else j = k;
    }
    if (i > 0) i--;
    d = t - p->t[i];
    keys = p->keys;
    h = p->t[i + 1] - p->t[i];
    coef = p->coef;
    if (pos != 0) {
        pos->x = PATH_CHANNEL(0);
        pos->y = PATH_CHANNEL(1);
        pos->z = PATH_CHANNEL(2);
    }
    if (ang != 0) {
        ang[0] = (Angle)PATH_CHANNEL(3);
        ang[1] = (Angle)PATH_CHANNEL(4);
        ang[2] = (Angle)PATH_CHANNEL(5);
    }
    if (extra != 0)
        *extra = (Sint32)PATH_CHANNEL(6);
}
