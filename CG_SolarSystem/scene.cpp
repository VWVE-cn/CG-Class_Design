// ============================================================================
// scene.cpp  --  天体数据表、初始化、每帧更新（周期公转）、坐标计算
// ============================================================================
#include "common.h"

Planet g_planets[MAX_PLANETS];
int    g_planetCount = 0;
int    g_sunIndex   = 0;
int    g_earthIndex = 3;

void sceneInit(void)
{
    // name, orbitR, radius, r,g,b, periodDays, spinSpeed, angle, spin, ring, rIn,rOut, parent, isSun
    static Planet DEFAULTS[] = {
      //  name       orbit  rad    R      G      B     period    spin  ang spin ring  rIn  rOut  par sun
        {"Sun",       0.0f, 6.0f, 1.00f,0.85f,0.30f,     0.0f,  8.0f, 0,0, 0, 0.0f,0.0f, -1, 1},
        {"Mercury",  14.0f, 0.8f, 0.62f,0.58f,0.52f,    87.97f, 20.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Venus",    20.0f, 1.5f, 0.90f,0.80f,0.55f,   224.70f, 12.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Earth",    28.0f, 1.6f, 0.20f,0.45f,0.85f,   365.26f, 15.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Moon",      3.2f, 0.45f,0.75f,0.75f,0.72f,    27.32f, 10.0f, 0,0, 0, 0.0f,0.0f,  3, 0},
        {"Mars",     36.0f, 1.1f, 0.80f,0.35f,0.18f,   686.98f, 14.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Jupiter",  52.0f, 4.2f, 0.85f,0.72f,0.52f,  4332.60f, 25.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Saturn",   68.0f, 3.5f, 0.92f,0.84f,0.62f, 10759.20f, 20.0f, 0,0, 1, 4.7f,7.6f, -1, 0},
        {"Uranus",   82.0f, 2.2f, 0.55f,0.85f,0.88f, 30687.00f, 18.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Neptune",  96.0f, 2.1f, 0.25f,0.40f,0.88f, 60190.00f, 18.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
        {"Pluto",   110.0f, 0.7f, 0.70f,0.65f,0.60f, 90560.00f, 12.0f, 0,0, 0, 0.0f,0.0f, -1, 0},
    };

    g_planetCount = (int)(sizeof(DEFAULTS) / sizeof(DEFAULTS[0]));
    if (g_planetCount > MAX_PLANETS) g_planetCount = MAX_PLANETS;
    for (int i = 0; i < g_planetCount; ++i) g_planets[i] = DEFAULTS[i];

    g_sunIndex   = 0;
    g_earthIndex = 3;

    g_dockPlanet    = g_earthIndex;
    g_ignoreCapture = -1;
}

// 每帧推进：角速度由"真实公转周期"反推，使时间显示有物理意义
void sceneUpdate(float dt)
{
    if (dt <= 0.0f) return;
    for (int i = 0; i < g_planetCount; ++i) {
        Planet &p = g_planets[i];
        float omega = 0.0f;
        if (p.periodDays > 0.0f)
            omega = 360.0f * BASE_DAYS_PER_SEC / p.periodDays;   // 度/秒(真实秒)

        p.angle += omega * dt;
        while (p.angle >= 360.0f) p.angle -= 360.0f;
        while (p.angle <    0.0f) p.angle += 360.0f;

        p.spin += p.spinSpeed * dt;
        while (p.spin >= 360.0f) p.spin -= 360.0f;
        while (p.spin <    0.0f) p.spin += 360.0f;
    }
}

void planetPos(int i, float *x, float *y, float *z)
{
    if (i < 0 || i >= g_planetCount) { *x = *y = *z = 0.0f; return; }
    Planet &p = g_planets[i];
    float rad = p.angle * CG_DEG2RAD;
    float ox  = p.orbitR * cosf(rad);
    float oz  = p.orbitR * sinf(rad);

    if (p.parent >= 0) {
        float bx, by, bz;
        planetPos(p.parent, &bx, &by, &bz);
        *x = bx + ox;  *y = by;  *z = bz + oz;
    } else {
        *x = ox;  *y = 0.0f;  *z = oz;
    }
}

float clampf(float v, float a, float b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

float frand01(unsigned int *seed)
{
    *seed = (*seed) * 1103515245u + 12345u;
    return (float)((*seed >> 16) & 0x7fff) / 32767.0f;
}
