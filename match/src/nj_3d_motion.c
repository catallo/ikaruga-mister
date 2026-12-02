/* nj_3d_motion.c: the chunk model's motion link draws, one for each model drawing routine: njCnkEasyDrawMotionLink,
   njCnkEasyMultiDrawMotionLink, njCnkSimpleDrawMotionLink and njCnkSimpleMultiDrawMotionLink. Each is njDrawMotionLink with
   its model drawing routine as the draw function (the game's code jumps to njDrawMotionLink with that routine in r6).
   njDrawMotionLink itself is the game's own routine (nj_mot_link.c), so these call it by name. */
#include "sdk.h"
#include "nj_3d_motion.h"

/* 8C0439B8: the motion link (object, link, rate) drawn with the Easy single-light model drawing */
void njCnkEasyDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion_link, Float rate)
{
    njDrawMotionLink(object, motion_link, rate, njCnkEasyDrawModel);
}

/* 8C0439C8: the motion link (object, link, rate) drawn with the Easy multi-light model drawing */
void njCnkEasyMultiDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion_link, Float rate)
{
    njDrawMotionLink(object, motion_link, rate, njCnkEasyMultiDrawModel);
}

/* 8C0439D8: the motion link (object, link, rate) drawn with the Simple single-light model drawing */
void njCnkSimpleDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion_link, Float rate)
{
    njDrawMotionLink(object, motion_link, rate, njCnkSimpleDrawModel);
}

/* 8C0439E8: the motion link (object, link, rate) drawn with the Simple multi-light model drawing */
void njCnkSimpleMultiDrawMotionLink(const NJS_CNK_OBJECT *object, const NJS_MOTION_LINK *motion_link, Float rate)
{
    njDrawMotionLink(object, motion_link, rate, njCnkSimpleMultiDrawModel);
}
