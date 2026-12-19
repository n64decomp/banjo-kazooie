#include <ultra64.h>
#include "core1/core1.h"
#include "math.h"

// Probably leftover debugging functions

static Gfx sgcdebugdraw_gfxSetup[] = {
    gsSPClearGeometryMode(0x00FFFF00), // clear geometry modes (bits 8–23)
    gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF),
    gsDPPipeSync(),
    gsDPPipelineMode(G_PM_1PRIMITIVE),
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetRenderMode(G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2),
    gsSPEndDisplayList()
};

// Draws an axis-aligned box in world coordinates
void gcdebugdraw_drawAABB(Gfx **gfx, Vtx **vtx, s32 min[3], s32 max[3], s32 rgb[3], s32 axis_blend[3], bool cull_back, bool opaque) {
    s32 view_pos[3];
    int y, z, x;
    s32 colors[3][4];

    viewport_getPosition_vec3w(view_pos);

    gSPDisplayList((*gfx)++, sgcdebugdraw_gfxSetup);

    if (cull_back) {
        gSPSetGeometryMode((*gfx)++, G_ZBUFFER | G_CULL_BACK);
    } else {
        gSPSetGeometryMode((*gfx)++, G_ZBUFFER | G_CULL_FRONT);
    }

    gSPVertex((*gfx)++, *vtx, 8, 0);
    
    for (y = 0; y < 2; y++) {
        for (z = 0; z < 2; z++) {
            for (x = 0; x < 2; x++) {
                (*vtx)->v.ob[0] = (s16) (((x == 0) ? min[0] : max[0]) - view_pos[0]);
                (*vtx)->v.ob[1] = (s16) (((y == 0) ? min[1] : max[1]) - view_pos[1]);
                (*vtx)->v.ob[2] = (s16) (((z == 0) ? min[2] : max[2]) - view_pos[2]);
                (*vtx)->v.flag = 0;
                (*vtx)->v.tc[0] = 0;
                (*vtx)->v.tc[1] = 0;
                (*vtx)->v.cn[0] = 0;
                (*vtx)->v.cn[1] = 0;
                (*vtx)->v.cn[2] = 0;
                (*vtx)->v.cn[3] = 0;
                (*vtx)++;
            }
        }
    }

    if (opaque) {
        for (y = 0; y < 3; y++) {
            for (x = 0; x < 3; x++) {
                colors[y][x] = (rgb[x] * axis_blend[y]) / 255;
            }
            colors[y][3] = 255;
        }
    } else {
        for (y = 0; y < 3; y++) {
            for (x = 0; x < 3; x++) {
                colors[y][x] = rgb[x];
            }
            colors[y][3] = axis_blend[y];
        }
    }

    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, colors[0][0], colors[0][1], colors[0][2], colors[0][3]);
    gSP2Triangles((*gfx)++, 7, 3, 5, 0, 5, 3, 1, 0);
    gSP1Quadrangle((*gfx)++, 6, 4, 0, 2, 0);

    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, colors[1][0], colors[1][1], colors[1][2], colors[1][3]);
    gSP1Quadrangle((*gfx)++, 7, 6, 2, 3, 0);
    gSP2Triangles((*gfx)++, 4, 5, 0, 0, 5, 1, 0, 0);

    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, colors[2][0], colors[2][1], colors[2][2], colors[2][3]);
    gSP1Quadrangle((*gfx)++, 5, 4, 6, 7, 0);
    gSP2Triangles((*gfx)++, 0, 1, 2, 0, 1, 3, 2, 0);
}

// Draws an axis-aligned vertical cylinder in world coordinates
void gcdebugdraw_drawCylinder(Gfx** gfx, Vtx** vtx, s32 center[3], s32 radius, s32 rgb[3]) {
    s32 view_pos[3];
    f32 arc;
    s32 quadrant;
    s32 dy;

    viewport_getPosition_vec3w(view_pos);

    for(quadrant = 0; quadrant < 4; quadrant++) {
        gSPDisplayList((*gfx)++, sgcdebugdraw_gfxSetup);
        gSPSetGeometryMode((*gfx)++, G_ZBUFFER);
        gSPVertex((*gfx)++, *vtx, 10, 0);

        for (arc = 0; arc <= 90; arc += 22.5) {
            for (dy = -300; dy < 900; dy += 600) {
                (*vtx)->v.ob[0] = ((ml_sin_deg(quadrant * 90 + arc) * radius) + (f32) center[0]) - view_pos[0];
                (*vtx)->v.ob[1] = ((dy / 2) + center[1]) - view_pos[1];
                (*vtx)->v.ob[2] = ((ml_cos_deg(quadrant * 90 + arc) * radius) + (f32) center[2]) - view_pos[2];
                (*vtx)->v.tc[0] = 0;
                (*vtx)->v.tc[1] = 0;
                (*vtx)->v.cn[0] = 0;
                (*vtx)->v.cn[1] = 0;
                (*vtx)->v.cn[2] = 0;
                (*vtx)->v.cn[3] = 0;
                (*vtx)++;
            }
        }
        gDPPipeSync((*gfx)++);
        
        for (arc = 0; arc < 4; arc++) {
            gDPSetPrimColor((*gfx)++, 0, 0, rgb[0], rgb[1], rgb[2], 90.0f + (quadrant * 25.0f) + (arc * 6.25f));
            gSP2Triangles((*gfx)++, arc * 2, arc * 2 + 3, arc * 2 + 1, arc * 2, arc * 2, arc * 2 + 2, arc * 2 + 3, arc * 2);
        }
    }
}

// Draws a thick line (actually two crossed quads) in world coordinates
void gcdebugdraw_drawLine(Gfx **gfx, Mtx **mtx, Vtx **vtx, f32 start[3], f32 end[3], f32 half_width, s32 rgba[4]) {
    int i, j;
    s32 pad;
    f32 delta[3];
    f32 perp_h[3], perp_v[3];
    f32 view_pos[3];
    f32 end_corrected[3];
    f32 direction[3];

    TUPLE_COPY(end_corrected, end);

    if ((start[0] != end_corrected[0]) || (start[1] != end_corrected[1]) || (start[2] != end_corrected[2])) {
        // if the line is purely vertical, the calculation would divide by 0, so shift the end-point minimal
        if ((start[0] == end_corrected[0]) && (start[2] == end_corrected[2])) {
            end_corrected[0] += 0.05;
        }

        TUPLE_DIFF_COPY(delta, end_corrected, start);
        ml_vec3f_normalize_copy(direction, delta);

        TUPLE_ASSIGN(perp_h, -direction[2], 0.0f, direction[0]);
        ml_vec3f_normalize(perp_h);
        TUPLE_SCALE(perp_h, half_width);

        TUPLE_CROSS_PRODUCT(perp_v, direction, perp_h);
        ml_vec3f_normalize(perp_v);
        TUPLE_SCALE(perp_v, half_width);

        viewport_getPosition_vec3f(view_pos);

        gSPDisplayList((*gfx)++, sgcdebugdraw_gfxSetup);
        gSPSetGeometryMode((*gfx)++, G_ZBUFFER);
        gSPVertex((*gfx)++, *vtx, 8, 0);

        for (i = 0; i < 2; i++) {
            for (j = -1; j < 3; j += 2) {
                (*vtx)->v.ob[0] = (start[0] + (i * delta[0]) + (j * perp_h[0])) - view_pos[0];
                (*vtx)->v.ob[1] = (start[1] + (i * delta[1]) + (j * perp_h[1])) - view_pos[1];
                (*vtx)->v.ob[2] = (start[2] + (i * delta[2]) + (j * perp_h[2])) - view_pos[2];
                (*vtx)->v.tc[0] = 0;
                (*vtx)->v.tc[1] = 0;
                (*vtx)->v.cn[0] = 0;
                (*vtx)->v.cn[1] = 0;
                (*vtx)->v.cn[2] = 0;
                (*vtx)->v.cn[3] = 0;
                (*vtx)++;
            }
        }

        for (i = 0; i < 2; i++) {
            for (j = -1; j < 3; j += 2) {
                (*vtx)->v.ob[0] = (start[0] + (i * delta[0]) + (j * perp_v[0])) - view_pos[0];
                (*vtx)->v.ob[1] = (start[1] + (i * delta[1]) + (j * perp_v[1])) - view_pos[1];
                (*vtx)->v.ob[2] = (start[2] + (i * delta[2]) + (j * perp_v[2])) - view_pos[2];
                (*vtx)->v.tc[0] = 0;
                (*vtx)->v.tc[1] = 0;
                (*vtx)->v.cn[0] = 0;
                (*vtx)->v.cn[1] = 0;
                (*vtx)->v.cn[2] = 0;
                (*vtx)->v.cn[3] = 0;
                (*vtx)++;
            }
        }

        gDPPipeSync((*gfx)++);
        gDPSetPrimColor((*gfx)++, 0, 0, rgba[0], rgba[1], rgba[2], rgba[3]);
        gSP1Quadrangle((*gfx)++, 0, 1, 3, 2, 0);
        gSP1Quadrangle((*gfx)++, 4, 5, 7, 6, 0);
    }
}

// Draws an arbitrary box in world coordinates
void gcdebugdraw_drawBox(Gfx **gfx, Vtx **vtx, f32 points[2][2][2][3], s32 rgb[3], s32 axis_alpha[3], bool cull_back) {
    f32 view_pos[3];
    int i, j, k;
    
    viewport_getPosition_vec3f(view_pos);

    gSPDisplayList((*gfx)++, sgcdebugdraw_gfxSetup);

    if (cull_back) {
        gSPSetGeometryMode((*gfx)++, G_CULL_BACK);
    } else {
        gSPSetGeometryMode((*gfx)++, G_CULL_FRONT);
    }

    gSPVertex((*gfx)++, *vtx, 8, 0);

#define point ((f32 *) ((u8 *) points + (i << 2) * sizeof(f32[3]) + (j << 1) * sizeof(f32[3]) + k * sizeof(f32[3])))

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 2; k++) {
                (*vtx)->v.ob[0] = point[0] - view_pos[0];
                (*vtx)->v.ob[1] = point[1] - view_pos[1];
                (*vtx)->v.ob[2] = point[2] - view_pos[2];
                (*vtx)->v.flag  = 0;
                (*vtx)->v.tc[0] = 0;
                (*vtx)->v.tc[1] = 0;
                (*vtx)->v.cn[0] = 0;
                (*vtx)->v.cn[1] = 0;
                (*vtx)->v.cn[2] = 0;
                (*vtx)->v.cn[3] = 0;
                (*vtx)++;
            }
        }
    }

#undef point

    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, rgb[0], rgb[1], rgb[2], axis_alpha[0]);
    gSP2Triangles((*gfx)++, 7, 3, 5, 0, 5, 3, 1, 0);
    gSP1Quadrangle((*gfx)++, 6, 4, 0, 2, 0);
    
    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, rgb[0], rgb[1], rgb[2], axis_alpha[1]);
    gSP1Quadrangle((*gfx)++, 7, 6, 2, 3, 0);
    gSP2Triangles((*gfx)++, 4, 5, 0, 0, 5, 1, 0, 0);
    
    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, rgb[0], rgb[1], rgb[2], axis_alpha[2]);
    gSP1Quadrangle((*gfx)++, 5, 4, 6, 7, 0);
    gSP2Triangles((*gfx)++, 0, 1, 2, 0, 1, 3, 2, 0);
}
