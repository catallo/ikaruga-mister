/* fall_spark.h: a falling spark (match/src/fall_spark.c): a family C part whose step is fall_spark_step; made by
   fall_spark_make from a spec, placed in the spec's table (8C0F4938 and on: data, not named yet). */
#ifndef FALL_SPARK_H
#define FALL_SPARK_H

#include "sdk.h"
#include "part.h"

Sint32 fall_spark_step(void *work);           /* 8C0BFE28 */
PartC *fall_spark_make(Uint8 *spec);          /* 8C0BFE98 */

#endif
