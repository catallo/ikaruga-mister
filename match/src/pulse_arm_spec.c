/* pulse_arm_spec.c: the spec maker of the pulsing arms (pulse_arm.h). A stage spec (0x40 bytes) makes an arm from it. */
#include "sdk.h"
#include "pulse_arm.h"

/* 8C0BFB38: makes an arm (pulse_arm_make, room 0x18 for its extra) from the spec: its speed x is the spec's float at +0x18
   (y and z 0), its step is pulse_arm_step; its extra: side from the spec's byte +0x3A, timer from its byte +0x39, step
   (spec +0x1C minus spec +0x18) / 64, amp 0x10000 when its speed x is above 0, else -0x10000. Returns the arm, or 0 */
PulseArm *pulse_arm_spec_make(Uint8 *spec)
{
    PulseArm *a;
    PulseExtra *e;

    a = pulse_arm_make(spec, 0x18);
    if (a == 0) {
        return 0;
    }
    e = a->extra;
    a->vel.x = *(Float *)(spec + 0x18);
    a->vel.y = 0.0f;
    a->vel.z = 0.0f;
    a->step = pulse_arm_step;
    e->side = spec[0x3A];
    e->unk_02 = 0;
    e->timer = spec[0x39];
    e->step = (*(Float *)(spec + 0x1C) - *(Float *)(spec + 0x18)) / 64.0f;
    if (a->vel.x > 0.0f) {
        e->amp = 65536.0f;
    } else {
        e->amp = -65536.0f;
    }
    return a;
}
