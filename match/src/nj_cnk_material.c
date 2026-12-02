/* nj_cnk_material.c: a chunk model's material chunk (types 0x10 to 0x17): its diffuse, ambient and specular colours as floats,
   and the blend of its head */
#include "sdk.h"
#include "nj_cnk.h"

void njSetkmCnkBlendMode(Uint32 head);

/* 8C0439F8: njCnkSetMaterial(head, p, diffuse, ambient, specular): the material chunk's colours, 4 bytes each (two 16-bit
   words: the second word's high byte, its low byte, the first word's high byte and its low byte are a, r, g, b), the
   type's bits 0, 1, 2 (type - 0x10) say which the chunk has (in that order). Each byte becomes byte / 255 in the buffer
   (4 floats a, r, g, b); a null buffer is skipped. The diffuse is the constant material instead when nj_flags bit 4 is
   set (even for a null buffer), and with bit 5 the constant material plus the colour, the product not rounded (fmac).
   Then the blend from the head. */
void njCnkSetMaterial(Uint32 head, Sint16 *p, Float *diffuse, Float *ambient, Float *specular)
{
    const Float k = 0.00392157f;
    Sint32 m = (head & 0xFF) - 0x10;
    Sint32 s1, s2;

    if (m & 1) {
        s1 = *p++;
        s2 = *p++;
        if (nj_flags & 0x10) {
            diffuse[0] = _nj_constant_material_.a;
            diffuse[1] = _nj_constant_material_.r;
            diffuse[2] = _nj_constant_material_.g;
            diffuse[3] = _nj_constant_material_.b;
        } else if (diffuse != 0) {
            if ((nj_flags & 0x20) == 0) {
                diffuse[0] = (Float)((Uint32)s2 >> 8 & 0xFF) * k;
                diffuse[1] = (Float)(s2 & 0xFF) * k;
                diffuse[2] = (Float)((Uint32)s1 >> 8 & 0xFF) * k;
                diffuse[3] = (Float)(s1 & 0xFF) * k;
            } else {
                diffuse[0] = CNK_FMAC(k, (Float)((Uint32)s2 >> 8 & 0xFF), _nj_constant_material_.a);
                diffuse[1] = CNK_FMAC(k, (Float)(s2 & 0xFF), _nj_constant_material_.r);
                diffuse[2] = CNK_FMAC(k, (Float)((Uint32)s1 >> 8 & 0xFF), _nj_constant_material_.g);
                diffuse[3] = CNK_FMAC(k, (Float)(s1 & 0xFF), _nj_constant_material_.b);
            }
        }
    }
    if (m & 2) {
        s1 = *p++;
        s2 = *p++;
        if (ambient != 0) {
            ambient[0] = (Float)((Uint32)s2 >> 8 & 0xFF) * k;
            ambient[1] = (Float)(s2 & 0xFF) * k;
            ambient[2] = (Float)((Uint32)s1 >> 8 & 0xFF) * k;
            ambient[3] = (Float)(s1 & 0xFF) * k;
        }
    }
    if (m & 4) {
        s1 = p[0];
        s2 = p[1];
        if (specular != 0) {
            specular[0] = (Float)((Uint32)s2 >> 8 & 0xFF) * k;
            specular[1] = (Float)(s2 & 0xFF) * k;
            specular[2] = (Float)((Uint32)s1 >> 8 & 0xFF) * k;
            specular[3] = (Float)(s1 & 0xFF) * k;
        }
    }
    njSetkmCnkBlendMode(head);
}
