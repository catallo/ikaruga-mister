/* quad_arm_make.h: makes a four-armed object (match/src/quad_arm_make.c) */
#ifndef QUAD_ARM_MAKE_H
#define QUAD_ARM_MAKE_H

void quad_arm_make(void);                   /* 8C0C8868 */

void quad_arm_node1_matrix(void *work);        /* 8C0C8840 */
void quad_arm_node20_matrix(void *work);       /* 8C0C884C */
void quad_arm_end(void *work);                 /* 8C0C8858 */

#endif
