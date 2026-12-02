/* own_motion.c: motions played on a model's object tree, and the camera's, the port's own (OWNLIB_PLAN.md), in place
   of match/src/nj_mot_core.c, nj_mot_interp.c, nj_mot_obj.c, nj_mot_link.c, nj_shape.c and nj_3d_motion.c, and of the bodies
   host/lib.c had for three routines that were never decompiled (the camera's motion and its short angle).

   A motion (the SDK's public NJS_MOTION, NjMotion.h) is a node for every object of the tree, in the tree's order. A
   node has a slot for each factor the motion's type names (a position, a turn, a scale ...): the factor's keys, each
   a frame number and its values, and how many there are. A frame between two keys takes a value between theirs,
   along a line or (positions and scales of a spline motion) an Overhauser spline through the keys around it.

   What the game calls: njStartMotionObj and njMotionTransformEx (its own walk of a model's nodes: the next node's
   place put on the current matrix), the four njCnk...DrawMotionLink (the walk done here, each object's model drawn),
   njCnkDrawShapeMotion (njCnkEasyDrawShapeMotion's, match/src/nj_misc2.c), and the camera's motion (8C058BDC, which
   nj_misc2.c's 8C058D14 gives the camera it then sets).

   A shape motion (njCnkDrawShapeMotion's second motion; the SDK's "compact shape", NJS_CSHAPELIST) moves a model's
   vertices: for each node of the tree it has a record for each vertex chunk of the node's model, with keys (a frame
   and a shape's number each) and which of a shape's key vertex chunks is that chunk's. Before a model is drawn each
   such chunk's vertices are written, in the model itself, as what lies between the two key shapes around the frame:
   positions, normals, colours, whichever the key chunks have (the last boss's head is drawn so).

   The values go onto the matrix stack, which the game's logic reads back (a boss's turret is where its node's matrix
   puts it): each is made with the sums the decompiled files made, a product-sum fused as they fused it (own.h's
   own_fused). Not done, as in the decompiled library (whose two routines for them were stand-ins): a motion's
   quaternion keys and its event keys; the run's last lines count any met. */
#include "sdk.h"
#include <string.h>
#include "own.h"

Sint32 njCnkEasyDrawModel(NJS_CNK_MODEL *model);
Sint32 njCnkEasyMultiDrawModel(NJS_CNK_MODEL *model);
Sint32 njCnkSimpleDrawModel(NJS_CNK_MODEL *model);
Sint32 njCnkSimpleMultiDrawModel(NJS_CNK_MODEL *model);
extern const NJS_MOTION *nj_cnk_motion;     /* the motion a shape's walk reads */
extern void *nj_shape_buf;                  /* njInitShape's and njSetShapeList's (own_misc.c) */
extern const NJS_CSHAPELIST *nj_shape_list;

unsigned own_motion_undone[2];              /* quaternion keys, event keys met */

/* a motion being read */
typedef struct {
    const Uint8 *node;      /* the node the next object takes: its factors' keys, then their counts */
    Uint32 factors;         /* a node's slots */
    Uint32 factor;          /* the slot the next value is read from */
    Float frame;
    Uint32 type;            /* NJD_MTYPE_...: which factors a node has */
    int spline;
    int events;             /* the motion hides and shows objects (event keys) */
    Uint16 event;
} WALK;

static WALK walks[2], *cur = &walks[0];
static Sint32 (*draw_model)(NJS_CNK_MODEL *);
static void (*each_object)(NJS_CNK_OBJECT *);

static const void *keys_of(Uint32 slot) { return ((const void *const *)cur->node)[slot]; }
static Uint32 count_of(Uint32 slot) { return ((const Uint32 *)(cur->node + 4 * cur->factors))[slot]; }

void njSetCurMotionInfoSlot(int slot) { cur = &walks[slot]; }
void njSetMotionCallback(void (*func)(NJS_CNK_OBJECT *obj)) { each_object = func; }

/* a motion begun at a frame; none: every object stands as it is */
void njStartMotionEx(const NJS_MOTION *motion, Float frame)
{
    memset(cur, 0, sizeof *cur);
    cur->frame = frame;
    if (motion == 0)
        return;
    cur->node = (const Uint8 *)motion->mdata;
    cur->type = motion->type;
    cur->spline = (motion->inp_fn & 0xC0) != 0;
    cur->factors = motion->inp_fn & 0xFF3F;
}

static void next_node(void)
{
    cur->node += 8 * cur->factors;
    cur->factor = 0;
}

/* ---- a value between two keys ---- */

/* the last of count keys (stride bytes each, its frame first, rising) whose frame is not after `at` */
static Uint32 key_at(const void *keys, Uint32 stride, Uint32 count, Uint32 at, int wide)
{
    Uint32 lo = 0, mid, frame;

    while (count - lo > 1) {
        mid = (lo + count) >> 1;
        frame = wide ? *(const Uint32 *)((const Uint8 *)keys + stride * mid)
                     : *(const Uint16 *)((const Uint8 *)keys + stride * mid);
        if ((wide ? at : (Uint16)at) < frame)
            count = mid;
        else
            lo = mid;
    }
    return lo;
}

/* the two keys a frame lies between (after the last, the first again), and how far it is from one to the other; the
   keys' frames are 32 bits */
static Float between(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint32 **a, const Uint32 **b)
{
    Float f = frame, from;
    Uint32 lo;
    Sint32 first, gap;

    if (f > 2147483648.0f)
        f = f + -4294967296.0f;
    lo = key_at(keys, stride, count, (Uint32)(Sint32)f, 1);
    *a = (const Uint32 *)((const Uint8 *)keys + stride * lo);
    *b = (const Uint32 *)((const Uint8 *)keys + (lo < count - 1 ? stride * (lo + 1) : 0));
    first = (Sint32)**a, gap = (Sint32)**b - first;
    from = (Float)first;
    if (first < 0)
        from = from + 4294967296.0f;
    f = frame - from;
    return gap > 0 ? f / (Float)gap : f;
}

/* the same for keys whose frames are 16 bits */
static Float between16(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint16 **a, const Uint16 **b)
{
    Uint32 lo = key_at(keys, stride, count, (Uint32)(Sint32)frame, 0);
    Float f;
    Sint16 gap;

    *a = (const Uint16 *)((const Uint8 *)keys + stride * lo);
    *b = (const Uint16 *)((const Uint8 *)keys + (lo < count - 1 ? stride * (lo + 1) : 0));
    gap = (Sint16)(**b - **a);
    f = frame - (Float)**a;
    return gap > 0 ? f / (Float)gap : f;
}

/* three floats along the line between two keys */
static void line_floats(const void *keys, Uint32 count, Float frame, Float *out)
{
    const NJS_MKEY_F *a, *b;
    Float t = between(frame, keys, sizeof *a, count, (const Uint32 **)&a, (const Uint32 **)&b);
    Sint32 k;

    for (k = 0; k < 3; k++)
        out[k] = own_fused(t, b->key[k] - a->key[k], a->key[k]);
}

/* three floats on the Overhauser spline through the key before, the two the frame lies between and the one after
   (the keys go round) */
static void spline_floats(const void *keys, Uint32 count, Float frame, Float *out)
{
    const NJS_MKEY_F *key = keys, *p0, *p1, *p2, *p3;
    Float f = frame, from, gap, t, t2, t3, w0, w1, w2, w3;
    Uint32 i;
    Sint32 apart, k;

    if (!(2147483648.0f > f))
        f = f - (2147483648.0f + 2147483648.0f);
    i = key_at(keys, sizeof *key, count, (Uint32)(Sint32)f, 1);
    p0 = &key[(count + i - 1) % count], p1 = &key[i], p2 = &key[(i + 1) % count], p3 = &key[(i + 2) % count];
    apart = (Sint32)p2->keyframe - (Sint32)p1->keyframe;
    gap = (Float)apart;
    if (gap < 0.0f)
        gap = gap + 4294967296.0f;
    from = (Float)(Sint32)p1->keyframe;
    if ((Sint32)p1->keyframe < 0)
        from = from + 4294967296.0f;
    t = (frame - from) / (apart > 0 ? gap : 1.0f);
    t2 = t * t, t3 = t * t2;
    w0 = ((t2 * 2.0f - t) - t3) * 0.5f;
    w1 = (t3 * 1.5f - t2 * 2.5f) + 1.0f;
    w2 = (t * 0.5f - t3 * 1.5f) + t2 * 2.0f;
    w3 = (t3 - t2) * 0.5f;
    for (k = 0; k < 3; k++)
        out[k] = own_fused(w3, p3->key[k], own_fused(w2, p2->key[k], own_fused(w0, p0->key[k], w1 * p1->key[k])));
}

/* n angles (32 bits each) along the line: the first key's plus the way times the difference of their low 16 bits */
static void line_angles(const void *keys, Uint32 count, Float frame, Angle *out, Sint32 n)
{
    const Uint32 *a, *b;
    Float t = between(frame, keys, 4 + 4 * (Uint32)n, count, &a, &b);
    Sint32 k;

    for (k = 1; k <= n; k++)
        out[k - 1] = (Sint32)(t * (Float)(Sint16)(b[k] - a[k]) + (Float)(Sint32)a[k]);
}

/* three short angles along the line */
static void line_short_angles(const void *keys, Uint32 count, Float frame, Sangle *out)
{
    const NJS_MKEY_SA *a, *b;
    Float t = between16(frame, keys, sizeof *a, count, (const Uint16 **)&a, (const Uint16 **)&b);
    Sint32 k;

    for (k = 0; k < 3; k++)
        out[k] = (Sangle)(Sint32)own_fused(t, (Float)(Sint16)(b->key[k] - a->key[k]), (Float)a->key[k]);
}

/* one short angle along the line (the camera's roll and its angle of view) */
static void line_short_angle(const void *keys, Uint32 count, Float frame, Sangle *out)
{
    const NJS_MKEY_SA1 *a, *b;
    Float t = between16(frame, keys, sizeof *a, count, (const Uint16 **)&a, (const Uint16 **)&b);

    *out = (Sangle)(Sint32)(t * (Float)(Sint16)(b->key - a->key) + (Float)a->key);
}

/* ---- the node's next factor: 1 and the value, or 0 when the node has no keys for it ---- */

static const void *next_keys(Uint32 *count)
{
    Uint32 slot = cur->factor++;

    *count = count_of(slot);
    return keys_of(slot);
}

Sint32 njGetMotionFloat3(Float *out)
{
    Uint32 n;
    const void *keys = next_keys(&n);

    if (keys == 0)
        return 0;
    if (cur->spline)
        spline_floats(keys, n, cur->frame, out);
    else
        line_floats(keys, n, cur->frame, out);
    return 1;
}

static Sint32 next_angles(Angle *out)
{
    Uint32 n;
    const void *keys = next_keys(&n);

    if (keys == 0)
        return 0;
    line_angles(keys, n, cur->frame, out, 3);
    return 1;
}

static Sint32 next_short_angles(Sangle *out)
{
    Uint32 n;
    const void *keys = next_keys(&n);

    if (keys == 0)
        return 0;
    line_short_angles(keys, n, cur->frame, out);
    return 1;
}

Sint32 _njGetMotionSangle1(Sangle *out)
{
    Uint32 n;
    const void *keys = next_keys(&n);

    if (keys == 0)
        return 0;
    line_short_angle(keys, n, cur->frame, out);
    return 1;
}

/* a slot whose keys this file does not read (quaternions, events): passed over, counted when it has keys */
static Sint32 next_undone(int which)
{
    Uint32 n;

    if (next_keys(&n) == 0)
        return 0;
    own_motion_undone[which]++;
    return 1;
}

/* ---- a motion on an object tree ---- */

void njStartMotionObj(const NJS_MOTION *motion, Float frame)
{
    cur = &walks[0];
    njStartMotionEx(motion, frame);
    /* (a motion with a camera's factors has one slot before the objects' in its first node) */
    if (cur->type & (NJD_MTYPE_VEC_3 | NJD_MTYPE_TARGET_3))
        cur->factor++;
    cur->events = (cur->type & NJD_MTYPE_EVENT_4) != 0;
    cur->event = 0;
}

enum { TURN_YXZ, TURN_ZXY, TURN_QUATERNION };

/* the object's own turn */
static int own_turn(const NJS_CNK_OBJECT *obj, Angle *ang, NJS_QUATERNION *quat)
{
    if (obj->evalflags & NJD_EVAL_QUATERNION) {
        memcpy(quat, &obj->re_quat, sizeof(Float));
        memcpy((Float *)quat + 1, obj->ang, 3 * sizeof(Float));
        return TURN_QUATERNION;
    }
    ang[0] = obj->ang[0], ang[1] = obj->ang[1], ang[2] = obj->ang[2];
    return obj->evalflags & NJD_EVAL_ZXY_ANG ? TURN_ZXY : TURN_YXZ;
}

/* the next object's place at the motion's frame: what the node has keys for is the motion's, the rest the object's
   own; all of it the object's own (and the motion not moved on) for an object the motion skips. Returns how it is
   turned */
int njGetMotionNodeData(const NJS_CNK_OBJECT *obj, Float pos[3], Angle ang[3], Float scl[3], NJS_QUATERNION *quat)
{
    int turned = 0, kind = TURN_YXZ;

    if (obj->evalflags & NJD_EVAL_SKIP) {
        memcpy(pos, obj->pos, 3 * sizeof(Float));
        memcpy(scl, obj->scl, 3 * sizeof(Float));
        return own_turn(obj, ang, quat);
    }
    if (!(cur->type & NJD_MTYPE_POS_0) || !njGetMotionFloat3(pos))
        memcpy(pos, obj->pos, 3 * sizeof(Float));
    if (cur->type & NJD_MTYPE_ANG_1) {
        turned = next_angles(ang);
    } else if (cur->type & NJD_MTYPE_SANG_1) {
        Sangle s[3];
        if ((turned = next_short_angles(s)) != 0)
            ang[0] = s[0], ang[1] = s[1], ang[2] = s[2];
    } else if (cur->type & NJD_MTYPE_QUAT_1) {
        next_undone(0);
    }
    if (turned)
        kind = obj->evalflags & NJD_EVAL_ZXY_ANG ? TURN_ZXY : TURN_YXZ;
    else
        kind = own_turn(obj, ang, quat);
    if (!(cur->type & NJD_MTYPE_SCL_2) || !njGetMotionFloat3(scl))
        memcpy(scl, obj->scl, 3 * sizeof(Float));
    if (cur->events && !next_undone(1)) {
        /* no event keys in this node: the object shows as it stands */
        if (obj->evalflags & NJD_EVAL_HIDE)
            cur->event |= 1;
        else
            cur->event &= 0xFFFE;
    }
    next_node();
    return kind;
}

/* the next object's place onto the current matrix */
void njMotionTransformEx(const NJS_CNK_OBJECT *obj)
{
    Float pos[3], scl[3];
    Angle ang[3];
    NJS_QUATERNION quat;
    int kind = njGetMotionNodeData(obj, pos, ang, scl, &quat);

    njTranslateEx((NJS_VECTOR *)pos);
    if (kind == TURN_QUATERNION)
        njQuaternionEx(&quat);
    else
        njRotateEx(ang, kind == TURN_ZXY);
    njScaleEx((NJS_VECTOR *)scl);
}

/* an object and its siblings: each one's place by the motion, its model drawn unless hidden, its children under it */
void njPushPopMotionLink(NJS_CNK_OBJECT *obj)
{
    for (; obj != 0; obj = obj->sibling) {
        Uint32 flags = obj->evalflags;

        njPushMatrixEx();
        njMotionTransformEx(obj);
        if (cur->events)                    /* the motion's event hides or shows it, for this draw */
            obj->evalflags = cur->event & 1 ? flags | NJD_EVAL_HIDE : flags & ~(Uint32)NJD_EVAL_HIDE;
        if (each_object != 0)
            each_object(obj);
        if (obj->model != 0 && !(obj->evalflags & NJD_EVAL_HIDE))
            draw_model(obj->model);
        if (cur->events)
            obj->evalflags = flags;
        if (obj->child != 0)
            njPushPopMotionLink(obj->child);
        njPopMatrixEx();
    }
}

/* (the SDK's header calls the motion a motion link: the game gives a motion) */
void njDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion, Float frame,
                      Sint32 (*draw)(NJS_CNK_MODEL *cnkmodel))
{
    njStartMotionObj((const NJS_MOTION *)motion, frame);
    draw_model = draw;
    njPushPopMotionLink((NJS_CNK_OBJECT *)object);
}

void njCnkEasyDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion, Float frame)
{
    njDrawMotionLink(object, motion, frame, njCnkEasyDrawModel);
}

void njCnkEasyMultiDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion, Float frame)
{
    njDrawMotionLink(object, motion, frame, njCnkEasyMultiDrawModel);
}

void njCnkSimpleDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion, Float frame)
{
    njDrawMotionLink(object, motion, frame, njCnkSimpleDrawModel);
}

void njCnkSimpleMultiDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion, Float frame)
{
    njDrawMotionLink(object, motion, frame, njCnkSimpleMultiDrawModel);
}

/* ---- shapes ---- */
typedef struct {            /* a vertex chunk of a node */
    const Uint32 *keys;     /* its keys: a frame and a shape's number each */
    Uint16 count;
    Uint16 list;            /* which of a shape's key vertex chunks is this chunk's */
} SHAPE_CHUNK;

typedef struct {            /* a node of a shape motion (an NJS_MDATA1) */
    const SHAPE_CHUNK *chunks;  /* none: the node's model is drawn as it is */
    Uint32 count;
} SHAPE_NODE;

typedef struct {            /* a key group's place between two shapes: the game's shape buffer has one for each group */
    Uint32 found;           /* the shape motion it was found for (shape_at.started then) */
    Uint32 from, to;        /* the shapes around the frame */
    Float rate;             /* how far from the one to the other */
} SHAPE_PLACE;

static struct {
    const SHAPE_NODE *node; /* the node the next object takes */
    Float frame;
    Uint32 started;         /* shape motions begun so far */
} shape_at;

enum { HAS_PLACE = 1, HAS_NORMAL = 2, HAS_COLOUR = 4, HAS_WORD = 8 };

/* what a vertex of a model's vertex chunk has; 0 for the kinds a shape does not move */
static int model_vertex(Uint32 type)
{
    switch (type) {
    case NJD_CV: return HAS_PLACE;
    case NJD_CV_D8: return HAS_PLACE | HAS_COLOUR;
    case NJD_CV_UF: return HAS_PLACE | HAS_WORD;
    case NJD_CV_VN: return HAS_PLACE | HAS_NORMAL;
    case NJD_CV_VN_D8: return HAS_PLACE | HAS_NORMAL | HAS_COLOUR;
    case NJD_CV_VN_UF:
    case NJD_CV_VN_NF: return HAS_PLACE | HAS_NORMAL | HAS_WORD;
    }
    return 0;
}

/* what a vertex of a key vertex chunk has; 0 for a kind that is none */
static int key_vertex(Uint32 type)
{
    switch (type) {
    case NJD_CV: return HAS_PLACE;
    case NJD_CV_D8: return HAS_PLACE | HAS_COLOUR;
    case NJD_CV_VN: return HAS_PLACE | HAS_NORMAL;
    case NJD_CV_VN_D8: return HAS_PLACE | HAS_NORMAL | HAS_COLOUR;
    case NJD_VN: return HAS_NORMAL;
    case NJD_VN_D8: return HAS_NORMAL | HAS_COLOUR;
    case NJD_D8: return HAS_COLOUR;
    }
    return 0;
}

/* a value between two keys' (the sum the decompiled library makes: the second product not rounded by itself) */
static Float shape_value(Float rate, Float rest, Float from, Float to)
{
    return (Float)((double)rest * (double)from + (double)(rate * to));
}

/* a vertex chunk's vertices (of the model's kind `type`) from the chunk's keys */
static void shape_vertices(Float *v, Uint32 type, const SHAPE_CHUNK *chunk)
{
    const NJS_CSHAPE_KEYGROUP *shapes = nj_shape_list->shapes;
    SHAPE_PLACE *place = (SHAPE_PLACE *)nj_shape_buf + shapes[chunk->keys[1]].groupId;
    const Uint16 *head;
    const Float *from, *to;
    Float rate, rest;
    int has, keys, n, k;

    if (place->found != shape_at.started) {    /* the group's place: once for each shape motion begun */
        const Uint32 *a, *b;

        place->rate = between(shape_at.frame, chunk->keys, 8, chunk->count, &a, &b);
        place->found = shape_at.started;
        place->from = a[1];
        place->to = b[1];
    }
    has = model_vertex(type);
    head = (const Uint16 *)shapes[place->from].cvlist[chunk->list].cv;
    keys = has != 0 ? key_vertex(head[0] & 0xFF) : 0;
    if (keys == 0) return;
    /* a key chunk: its kind, its size in words, the values; a vertex takes three words a place or a normal, one a colour */
    n = head[1] / (3 * ((keys & HAS_PLACE) != 0) + 3 * ((keys & HAS_NORMAL) != 0) + ((keys & HAS_COLOUR) != 0));
    from = (const Float *)(head + 2);
    to = (const Float *)((const Uint16 *)shapes[place->to].cvlist[chunk->list].cv + 2);
    rate = place->rate;
    rest = 1.0f - rate;
    for (; n > 0; n--) {
        if (has & HAS_PLACE) {
            if (keys & HAS_PLACE) {
                for (k = 0; k < 3; k++) v[k] = shape_value(rate, rest, from[k], to[k]);
                from += 3, to += 3;
            }
            v += 3;
        }
        if (has & HAS_NORMAL) {
            if (keys & HAS_NORMAL) {
                for (k = 0; k < 3; k++) v[k] = shape_value(rate, rest, from[k], to[k]);
                from += 3, to += 3;
            }
            v += 3;
        }
        if (has & HAS_COLOUR) {
            if (keys & HAS_COLOUR) {        /* each of the four bytes by itself, cut to a whole number */
                const Uint8 *cf = (const Uint8 *)from, *ct = (const Uint8 *)to;

                for (k = 0; k < 4; k++) ((Uint8 *)v)[k] = (Uint8)(Sint32)shape_value(rate, rest, (Float)cf[k], (Float)ct[k]);
                from++, to++;
            }
            v++;
        }
        if (has & HAS_WORD) v++;
    }
}

/* a model's vertex chunks, as many from the first as the node has records for, written from the shapes. A vertex
   chunk: its kind (the low byte of the first 16 bits), its size in words after the first two 16 bits, a word of
   offset and count, the vertices */
static void shape_model(const NJS_CNK_MODEL *model)
{
    const Uint16 *chunk = (const Uint16 *)model->vlist;
    Uint32 i;

    for (i = 0; i < shape_at.node->count; i++) {
        shape_vertices((Float *)(chunk + 4), chunk[0] & 0xFF, &shape_at.node->chunks[i]);
        chunk += 2 + 2 * chunk[1];
    }
}

/* an object and its siblings with a shape: as njPushPopMotionLink (an object's own place when there is no motion);
   an object not marked out of the shape takes the shape motion's next node, and its model's vertices from it */
static void shape_walk(NJS_CNK_OBJECT *obj)
{
    for (; obj != 0; obj = obj->sibling) {
        Uint32 flags = obj->evalflags;
        int moved = nj_cnk_motion != 0;

        njPushMatrixEx();
        if (moved) {
            njMotionTransformEx(obj);
            if (cur->events)
                obj->evalflags = cur->event & 1 ? flags | NJD_EVAL_HIDE : flags & ~(Uint32)NJD_EVAL_HIDE;
        } else {
            if (!(flags & NJD_EVAL_UNIT_POS)) njTranslateEx((NJS_VECTOR *)obj->pos);
            if (!(flags & NJD_EVAL_UNIT_ANG)) {
                if (flags & NJD_EVAL_QUATERNION) njQuaternionEx2(obj->re_quat, (Float *)obj->ang);
                else njRotateEx(obj->ang, flags & NJD_EVAL_ZXY_ANG);
            }
            if (!(flags & NJD_EVAL_UNIT_SCL)) njScaleEx((NJS_VECTOR *)obj->scl);
        }
        if (each_object != 0)
            each_object(obj);
        if (obj->model != 0 && !(obj->evalflags & NJD_EVAL_HIDE)) {
            if (!(obj->evalflags & NJD_EVAL_SHAPE_SKIP) && shape_at.node->chunks != 0)
                shape_model(obj->model);
            draw_model(obj->model);
        }
        if (!(obj->evalflags & NJD_EVAL_SHAPE_SKIP))
            shape_at.node++;
        if (moved && cur->events)
            obj->evalflags = flags;
        if (obj->child != 0)
            shape_walk(obj->child);
        njPopMatrixEx();
    }
}

/* a model drawn with a motion and, when there is one, a shape */
void njCnkDrawShapeMotion(const NJS_CNK_OBJECT *object, const NJS_MOTION *motion, const NJS_MOTION *shape, Float frame,
                          Float sframe, Sint32 (*pDrawFunc)(NJS_CNK_MODEL *cnkmodel))
{
    nj_cnk_motion = motion;
    if (motion != 0)
        njStartMotionObj(motion, frame);
    draw_model = pDrawFunc;
    if (shape == 0) {
        njPushPopMotionLink((NJS_CNK_OBJECT *)object);
        return;
    }
    shape_at.node = (const SHAPE_NODE *)shape->mdata;
    shape_at.frame = sframe;
    shape_at.started++;
    shape_walk((NJS_CNK_OBJECT *)object);
}

/* ---- the camera's motion ---- */

/* the camera at a frame of its motion: its place, the way it looks (a vector, or a point looked at, less its place),
   its roll and its angle of view, into the four places outs points at; what the motion has no keys for is the
   camera's own */
void FUN_8c058bdc(void *obj, void *motion, void **outs, Float frame)
{
    const NJS_CAMERA *cam = obj;
    Float *pos = outs[0], *vec = outs[1];
    Sangle *roll = outs[2], *ang = outs[3];
    Uint32 type;

    cur = &walks[0];
    njStartMotionEx(motion, frame);
    type = cur->type;
    *roll = cam->roll;
    if (!(type & NJD_MTYPE_POS_0) || !njGetMotionFloat3(pos))
        pos[0] = cam->px, pos[1] = cam->py, pos[2] = cam->pz;
    /* a turn's and a scale's slots are not a camera's */
    if (type & (NJD_MTYPE_ANG_1 | NJD_MTYPE_SANG_1 | NJD_MTYPE_QUAT_1))
        cur->factor++;
    if (type & NJD_MTYPE_SCL_2)
        cur->factor++;
    if (type & NJD_MTYPE_TARGET_3) {
        if (njGetMotionFloat3(vec))
            vec[0] -= pos[0], vec[1] -= pos[1], vec[2] -= pos[2];
        else
            vec[0] = cam->vx, vec[1] = cam->vy, vec[2] = cam->vz;
    } else if (!(type & NJD_MTYPE_VEC_3) || !njGetMotionFloat3(vec)) {
        vec[0] = cam->vx, vec[1] = cam->vy, vec[2] = cam->vz;
    }
    if (type & NJD_MTYPE_EVENT_4)
        cur->factor++;
    if ((type & NJD_MTYPE_ROLL_6) && !_njGetMotionSangle1(roll))
        *roll = cam->roll;
    if (!(type & NJD_MTYPE_ANGLE_7) || !_njGetMotionSangle1(ang))
        *ang = cam->ang;
}

/* ---- what host/lib.c's stand-ins still name ---- */
void njGetMotionLinearKeys16(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint16 **k0,
                             const Uint16 **k1, Float *t)
{
    *t = between16(frame, keys, stride, count, k0, k1);
}

void njMotionIntLinearSA1(const void *keys, Uint32 count, Float frame, Sangle *out)
{
    line_short_angle(keys, count, frame, out);
}
