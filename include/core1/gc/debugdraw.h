#ifndef BANJO_KAZOOIE_CORE1_GC_DEBUGDRAW_H
#define BANJO_KAZOOIE_CORE1_GC_DEBUGDRAW_H

#include <ultra64.h>
#include "bool.h"

void gcdebugdraw_drawAABB(Gfx **gfx, Vtx **vtx, s32 min[3], s32 max[3], s32 rgb[3], s32 axis_blend[3], bool cull_back, bool opaque);
void gcdebugdraw_drawCylinder(Gfx** gfx, Vtx** vtx, s32 center[3], s32 radius, s32 rgb[3]);
void gcdebugdraw_drawLine(Gfx **gfx, Mtx **mtx, Vtx **vtx, f32 start[3], f32 end[3], f32 half_width, s32 rgba[4]);
void gcdebugdraw_drawBox(Gfx **gfx, Vtx **vtx, f32 points[2][2][2][3], s32 rgb[3], s32 axis_alpha[3], bool cull_back);

#endif
