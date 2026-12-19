// ============================================================================
// render.cpp  --  绘制：星空、小行星带、轨道、太阳光晕、行星(程序化细节)、飞船、HUD
// ============================================================================
#include "common.h"


// 星空

#define STAR_COUNT 1500
static float s_stars[STAR_COUNT * 3];
static int   s_starInit = 0;

static void buildStars(void)
{
    unsigned int seed = 20261212u;
    for (int i = 0; i < STAR_COUNT; ++i) {
        float u = frand01(&seed) * 2.0f - 1.0f;
        float th = frand01(&seed) * 2.0f * CG_PI;
        float r = sqrtf(1.0f - u * u);
        float R = 900.0f;
        s_stars[i * 3 + 0] = R * r * cosf(th);
        s_stars[i * 3 + 1] = R * u;
        s_stars[i * 3 + 2] = R * r * sinf(th);
    }
    s_starInit = 1;
}

void drawStarfield(void)
{
    if (!s_starInit) buildStars();
    glDisable(GL_LIGHTING);
    glPointSize(1.6f);
    glColor3f(0.85f, 0.88f, 1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < STAR_COUNT; ++i)
        glVertex3f(s_stars[i * 3], s_stars[i * 3 + 1], s_stars[i * 3 + 2]);
    glEnd();
    glPointSize(1.0f);
    if (g_lightOn) glEnable(GL_LIGHTING);
}


// 小行星带

#define BELT_COUNT 1600
static float s_belt[BELT_COUNT * 3];
static int   s_beltInit = 0;

static void buildBelt(void)
{
    unsigned int seed = 998877u;
    for (int i = 0; i < BELT_COUNT; ++i) {
        float a = frand01(&seed) * 2.0f * CG_PI;
        float r = 120.0f + frand01(&seed) * 12.0f;
        s_belt[i * 3 + 0] = r * cosf(a);
        s_belt[i * 3 + 1] = (frand01(&seed) - 0.5f) * 4.0f;
        s_belt[i * 3 + 2] = r * sinf(a);
    }
    s_beltInit = 1;
}

void drawAsteroidBelt(void)
{
    if (!s_beltInit) buildBelt();
    glDisable(GL_LIGHTING);
    glPointSize(2.0f);
    glColor3f(0.55f, 0.52f, 0.48f);
    glBegin(GL_POINTS);
    for (int i = 0; i < BELT_COUNT; ++i)
        glVertex3f(s_belt[i * 3], s_belt[i * 3 + 1], s_belt[i * 3 + 2]);
    glEnd();
    glPointSize(1.0f);
    if (g_lightOn) glEnable(GL_LIGHTING);
}


// 轨道线

void drawOrbits(void)
{
    glDisable(GL_LIGHTING);
    glColor3f(0.22f, 0.28f, 0.38f);
    glLineWidth(1.0f);
    for (int i = 0; i < g_planetCount; ++i) {
        if (g_planets[i].parent >= 0) continue;
        if (g_planets[i].orbitR <= 0.0f) continue;
        float R = g_planets[i].orbitR;
        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 192; ++k) {
            float a = 2.0f * CG_PI * k / 192.0f;
            glVertex3f(R * cosf(a), 0.0f, R * sinf(a));
        }
        glEnd();
    }
    if (g_lightOn) glEnable(GL_LIGHTING);
}


// 太阳光晕

void drawSunGlow(float r)
{
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (int k = 0; k < 3; ++k) {
        float rr = r * (1.15f + 0.22f * (float)k);
        float aa = 0.30f / (float)(k + 1);
        glColor4f(1.0f, 0.85f, 0.35f, aa);
        glutSolidSphere(rr, 20, 14);
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (g_lightOn) glEnable(GL_LIGHTING);
}

// ===========================================================================
// 行星表面：程序化细节（逐顶点颜色，无需纹理素材）
// ===========================================================================

// 平滑噪声（叠加正弦，模拟 fbm）
static float fbm3(float x, float y, float z)
{
    float v = 0.0f, a = 0.5f, f = 1.0f;
    for (int i = 0; i < 3; ++i) {
        float s = sinf(x * f + (float)i * 1.70f)
                * sinf(y * f * 1.31f + (float)i * 2.30f)
                * sinf(z * f * 0.93f + (float)i * 3.10f);
        v += a * (0.5f + 0.5f * s);
        a *= 0.5f;
        f *= 2.13f;
    }
    return v;   // 约 0..0.9
}

static float mixf(float a, float b, float t) { return a + (b - a) * t; }

// 根据天体下标 + 单位方向，算出该顶点颜色
static void planetColor(int idx, float nx, float ny, float nz,
                        float *outR, float *outG, float *outB)
{
    float lat = asinf(clampf(ny, -1.0f, 1.0f));   // 纬度(-pi/2..pi/2)
    float lon = atan2f(nz, nx);                   // 经度
    float al  = fabsf(lat);
    float n1 = fbm3(nx * 3.0f, ny * 3.0f, nz * 3.0f);
    float n2 = fbm3(nx * 8.0f + 5.0f, ny * 8.0f, nz * 8.0f);
    float r = 0.7f, g = 0.7f, b = 0.7f;

    switch (idx) {
    case 1: // Mercury：灰岩 + 陨石坑麻点
        r = 0.62f; g = 0.58f; b = 0.52f;
        {
            float m = 0.72f + 0.55f * n2;
            if (n2 > 0.66f) m *= 0.72f;   // 坑洼变暗
            r *= m; g *= m; b *= m;
        }
        break;

    case 2: // Venus：厚云，黄色旋涡带
        {
            float swirl = 0.5f + 0.5f * sinf(lat * 9.0f + n1 * 6.0f);
            float m = 0.82f + 0.24f * swirl;
            r = 0.93f * m; g = 0.80f * m; b = 0.52f * m;
        }
        break;

    case 3: // Earth：海洋 + 大陆 + 云 + 极冠
        {
            float mask = fbm3(nx * 2.1f + 11.0f, ny * 2.1f, nz * 2.1f);
            if (mask > 0.52f) {                       // 陆地
                float t = (mask - 0.52f) / 0.48f;
                r = 0.12f + 0.22f * t;
                g = 0.34f + 0.24f * t;
                b = 0.13f + 0.08f * t;
                if (n2 > 0.60f) { r = 0.56f; g = 0.46f; b = 0.24f; }  // 沙漠
            } else {                                   // 海洋
                r = 0.05f; g = 0.20f; b = 0.50f;
            }
            float cl = fbm3(nx * 4.0f + 31.0f, ny * 4.0f, nz * 4.0f);  // 云
            if (cl > 0.64f) {
                float t = (cl - 0.64f) / 0.36f;
                r = mixf(r, 0.96f, t * 0.75f);
                g = mixf(g, 0.97f, t * 0.75f);
                b = mixf(b, 0.99f, t * 0.75f);
            }
            if (al > 1.18f) {                          // 极冠
                float t = clampf((al - 1.18f) / 0.35f, 0.0f, 1.0f);
                r = mixf(r, 0.93f, t); g = mixf(g, 0.95f, t); b = mixf(b, 0.98f, t);
            }
        }
        break;

    case 4: // Moon：灰 + 坑
        {
            float m = 0.70f + 0.45f * n2;
            if (n2 > 0.64f) m *= 0.80f;
            r = 0.74f * m; g = 0.73f * m; b = 0.70f * m;
        }
        break;

    case 5: // Mars：铁锈红 + 暗斑 + 极冠
        {
            r = 0.70f; g = 0.33f; b = 0.18f;
            if (n2 < 0.42f) { r *= 0.68f; g *= 0.68f; b *= 0.70f; }
            r *= (0.92f + 0.16f * n1); g *= (0.92f + 0.16f * n1);
            if (al > 1.24f) {
                float t = clampf((al - 1.24f) / 0.28f, 0.0f, 1.0f);
                r = mixf(r, 0.95f, t); g = mixf(g, 0.96f, t); b = mixf(b, 0.98f, t);
            }
        }
        break;

    case 6: // Jupiter：明显纬度条带 + 大红斑
        {
            float band = 0.5f + 0.5f * sinf(lat * 13.0f + n1 * 3.2f);
            r = mixf(0.90f, 0.62f, band);
            g = mixf(0.84f, 0.44f, band);
            b = mixf(0.70f, 0.32f, band);
            float dlat = lat + 0.35f;                  // 大红斑纬度约 -20 度
            float dlon = lon - 1.7f;
            while (dlon >  CG_PI) dlon -= 2.0f * CG_PI;
            while (dlon < -CG_PI) dlon += 2.0f * CG_PI;
            if (dlat * dlat + dlon * dlon * 0.18f < 0.045f) { r = 0.78f; g = 0.34f; b = 0.24f; }
        }
        break;

    case 7: // Saturn：柔和金色条带
        {
            float band = 0.5f + 0.5f * sinf(lat * 11.0f + n1 * 2.4f);
            r = mixf(0.94f, 0.82f, band);
            g = mixf(0.86f, 0.72f, band);
            b = mixf(0.64f, 0.50f, band);
        }
        break;

    case 8: // Uranus：淡青，极轻微变化
        {
            float band = 0.5f + 0.5f * sinf(lat * 7.0f + n1 * 2.0f);
            r = 0.52f + 0.05f * band;
            g = 0.84f + 0.04f * band;
            b = 0.88f + 0.03f * band;
        }
        break;

    case 9: // Neptune：深蓝 + 条带 + 大暗斑
        {
            float band = 0.5f + 0.5f * sinf(lat * 8.0f + n1 * 2.2f);
            r = mixf(0.18f, 0.28f, band);
            g = mixf(0.32f, 0.45f, band);
            b = mixf(0.78f, 0.90f, band);
            float dlat = lat + 0.40f;
            float dlon = lon - 2.4f;
            while (dlon >  CG_PI) dlon -= 2.0f * CG_PI;
            while (dlon < -CG_PI) dlon += 2.0f * CG_PI;
            if (dlat * dlat + dlon * dlon * 0.20f < 0.03f) { r *= 0.55f; g *= 0.55f; b *= 0.75f; }
        }
        break;

    case 10: // Pluto：灰褐斑驳
        {
            float m = 0.80f + 0.40f * n1;
            r = 0.70f * m; g = 0.62f * m; b = 0.54f * m;
        }
        break;

    default:
        r = g_planets[idx].cr; g = g_planets[idx].cg; b = g_planets[idx].cb;
        break;
    }

    *outR = clampf(r, 0.0f, 1.0f);
    *outG = clampf(g, 0.0f, 1.0f);
    *outB = clampf(b, 0.0f, 1.0f);
}

// 生成球面几何（带逐顶点颜色与法线）
static void buildSphereGeom(int idx, float R, int stacks, int slices)
{
    for (int i = 0; i < stacks; ++i) {
        float lat0 = -CG_PI * 0.5f + CG_PI * (float)i / (float)stacks;
        float lat1 = -CG_PI * 0.5f + CG_PI * (float)(i + 1) / (float)stacks;
        float y0 = sinf(lat0), r0 = cosf(lat0);
        float y1 = sinf(lat1), r1 = cosf(lat1);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j) {
            float lon = 2.0f * CG_PI * (float)j / (float)slices;
            float cx = cosf(lon), cz = sinf(lon);
            float cr, cg, cb;

            float nx0 = r0 * cx, ny0 = y0, nz0 = r0 * cz;
            planetColor(idx, nx0, ny0, nz0, &cr, &cg, &cb);
            glColor3f(cr, cg, cb);
            glNormal3f(nx0, ny0, nz0);
            glVertex3f(R * nx0, R * ny0, R * nz0);

            float nx1 = r1 * cx, ny1 = y1, nz1 = r1 * cz;
            planetColor(idx, nx1, ny1, nz1, &cr, &cg, &cb);
            glColor3f(cr, cg, cb);
            glNormal3f(nx1, ny1, nz1);
            glVertex3f(R * nx1, R * ny1, R * nz1);
        }
        glEnd();
    }
}

// 每个天体的显示列表（预编译，避免每帧重算噪声）
static GLuint s_planetList[MAX_PLANETS];
static int    s_planetInit[MAX_PLANETS];

static GLuint planetListOf(int i)
{
    if (!s_planetInit[i]) {
        Planet &p = g_planets[i];
        int slices = (p.radius > 2.5f) ? 128 : (p.radius > 1.5f ? 96 : 64);
        int stacks = slices / 2;
        s_planetList[i] = glGenLists(1);
        glNewList(s_planetList[i], GL_COMPILE);
        buildSphereGeom(i, p.radius, stacks, slices);
        glEndList();
        s_planetInit[i] = 1;
    }
    return s_planetList[i];
}

// ---------------------------------------------------------------------------
// 单个天体（含环）
// ---------------------------------------------------------------------------
void drawPlanetAndRing(int i)
{
    Planet &p = g_planets[i];
    float x, y, z;
    planetPos(i, &x, &y, &z);

    if (p.isSun) {
        glDisable(GL_LIGHTING);
        glColor3f(p.cr, p.cg, p.cb);
        glPushMatrix();
        glTranslatef(x, y, z);
        if (g_wire) glutWireSphere(p.radius, 24, 16);
        else        glutSolidSphere(p.radius, 32, 24);
        glPopMatrix();
        drawSunGlow(p.radius);
        if (g_lightOn) glEnable(GL_LIGHTING);
        return;
    }

    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(p.spin, 0.0f, 1.0f, 0.0f);
    if (g_wire) {
        glColor3f(p.cr, p.cg, p.cb);
        glutWireSphere(p.radius, 20, 14);
    } else {
        glCallList(planetListOf(i));
    }
    glPopMatrix();

    if (p.hasRing) {
        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(18.0f, 1.0f, 0.0f, 0.0f);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glColor4f(0.92f, 0.86f, 0.65f, 0.55f);
        glBegin(GL_TRIANGLE_STRIP);
        for (int k = 0; k <= 96; ++k) {
            float a = 2.0f * CG_PI * k / 96.0f;
            float ca = cosf(a), sa = sinf(a);
            glVertex3f(p.ringOut * ca, 0.0f, p.ringOut * sa);
            glVertex3f(p.ringIn  * ca, 0.0f, p.ringIn  * sa);
        }
        glEnd();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        if (g_lightOn) glEnable(GL_LIGHTING);
        glPopMatrix();
    }
}

// ---------------------------------------------------------------------------
// 飞船（多零件手搓模型，同前）
// ---------------------------------------------------------------------------
static GLUquadric* getQuad(void)
{
    static GLUquadric *q = NULL;
    if (!q) { q = gluNewQuadric(); gluQuadricNormals(q, GLU_SMOOTH); }
    return q;
}

void drawShip(float x, float z, float heading, int docked)
{
    GLUquadric *q = getQuad();

    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(-heading, 0.0f, 1.0f, 0.0f);
    glScalef(SHIP_DRAW_SCALE, SHIP_DRAW_SCALE, SHIP_DRAW_SCALE);

    glColor3f(0.72f, 0.76f, 0.83f);
    glPushMatrix();
    glTranslatef(-1.15f, 0.0f, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    gluCylinder(q, 0.30f, 0.26f, 2.10f, 20, 6);
    glPopMatrix();

    glColor3f(0.86f, 0.89f, 0.95f);
    glPushMatrix();
    glTranslatef(0.95f, 0.0f, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    gluCylinder(q, 0.26f, 0.0f, 0.85f, 20, 4);
    glPopMatrix();

    glColor3f(0.95f, 0.55f, 0.30f);
    glPushMatrix();
    glTranslatef(1.78f, 0.0f, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    gluCylinder(q, 0.06f, 0.0f, 0.32f, 10, 2);
    glPopMatrix();

    glColor3f(0.35f, 0.62f, 0.90f);
    glPushMatrix();
    glTranslatef(0.30f, 0.20f, 0.0f);
    glScalef(0.55f, 0.42f, 0.42f);
    glutSolidSphere(0.5f, 16, 12);
    glPopMatrix();

    glColor3f(0.62f, 0.68f, 0.78f);
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix();
        glTranslatef(-0.35f, 0.0f, (float)s * 0.55f);
        glRotatef((float)(-s) * 22.0f, 0.0f, 1.0f, 0.0f);
        glScalef(1.70f, 0.07f, 0.95f);
        glutSolidCube(1.0f);
        glPopMatrix();
    }

    glColor3f(0.55f, 0.30f, 0.25f);
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix();
        glTranslatef(-0.20f, 0.0f, (float)s * 1.15f);
        glScalef(0.55f, 0.10f, 0.10f);
        glutSolidCube(1.0f);
        glPopMatrix();
    }

    glColor3f(0.70f, 0.75f, 0.82f);
    glPushMatrix();
    glTranslatef(-0.95f, 0.32f, 0.0f);
    glScalef(0.55f, 0.75f, 0.06f);
    glutSolidCube(1.0f);
    glPopMatrix();

    glColor3f(0.65f, 0.70f, 0.78f);
    glPushMatrix();
    glTranslatef(-0.95f, 0.0f, 0.0f);
    glScalef(0.50f, 0.06f, 1.10f);
    glutSolidCube(1.0f);
    glPopMatrix();

    for (int s = -1; s <= 1; s += 2) {
        glColor3f(0.30f, 0.32f, 0.36f);
        glPushMatrix();
        glTranslatef(-1.15f, 0.0f, (float)s * 0.16f);
        glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
        gluCylinder(q, 0.13f, 0.11f, 0.25f, 14, 3);
        glPopMatrix();

        if (!docked) {
            glDisable(GL_LIGHTING);
            glColor3f(1.0f, 0.55f, 0.15f);
            glPushMatrix();
            glTranslatef(-1.15f, 0.0f, (float)s * 0.16f);
            glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
            gluCylinder(q, 0.10f, 0.0f, 0.70f, 10, 2);
            glPopMatrix();
            if (g_lightOn) glEnable(GL_LIGHTING);
        }
    }

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// 3D 观赏场景
// ---------------------------------------------------------------------------
void drawScene3D(void)
{
    GLfloat lp[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    if (g_lightOn) { glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glLightfv(GL_LIGHT0, GL_POSITION, lp); }
    else           { glDisable(GL_LIGHTING); }

    if (g_starOn) drawStarfield();
    if (g_orbitOn) drawOrbits();
    drawAsteroidBelt();

    for (int i = 0; i < g_planetCount; ++i)
        drawPlanetAndRing(i);

    if (g_selected >= 0 && g_selected < g_planetCount) {
        float x, y, z;
        planetPos(g_selected, &x, &y, &z);

        // 相机位置（与 camera.cpp 一致，用于构造朝向相机的圆环）
        float th = g_camTheta * CG_DEG2RAD, ph = g_camPhi * CG_DEG2RAD;
        float ex = x + g_camDist * cosf(ph) * cosf(th);
        float ey = y + g_camDist * sinf(ph);
        float ez = z + g_camDist * cosf(ph) * sinf(th);

        float nx = ex - x, ny = ey - y, nz = ez - z;
        float nl = sqrtf(nx * nx + ny * ny + nz * nz);
        if (nl < 1e-4f) nl = 1.0f;
        nx /= nl; ny /= nl; nz /= nl;

        // u = normalize(up x n), up=(0,1,0)
        float ux = nz, uy = 0.0f, uz = -nx;
        float ul = sqrtf(ux * ux + uz * uz);
        if (ul < 1e-4f) { ux = 1.0f; uy = 0.0f; uz = 0.0f; ul = 1.0f; }
        ux /= ul; uz /= ul;
        // v = n x u
        float vx = ny * uz - nz * uy;
        float vy = nz * ux - nx * uz;
        float vz = nx * uy - ny * ux;

        float R = g_planets[g_selected].radius * 1.35f;

        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 1.0f, 0.2f);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 96; ++k) {
            float a = 2.0f * CG_PI * k / 96.0f;
            float ca = cosf(a), sa = sinf(a);
            glVertex3f(x + R * (ux * ca + vx * sa),
                       y + R * (uy * ca + vy * sa),
                       z + R * (uz * ca + vz * sa));
        }
        glEnd();
        glLineWidth(1.0f);
        if (g_lightOn) glEnable(GL_LIGHTING);
    }
}

// ---------------------------------------------------------------------------
// 2D 俯视场景
// ---------------------------------------------------------------------------
void drawSceneTopDown(void)
{
    GLfloat lp[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    if (g_lightOn) { glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glLightfv(GL_LIGHT0, GL_POSITION, lp); }
    else           { glDisable(GL_LIGHTING); }

    if (g_starOn) drawStarfield();
    if (g_orbitOn) drawOrbits();
    drawAsteroidBelt();

    for (int i = 0; i < g_planetCount; ++i)
        drawPlanetAndRing(i);

    if (g_state != ST_VIEW) {
        int docked = (g_state == ST_PREPARE || g_state == ST_LANDED);
        drawShip(g_shipX, g_shipZ, g_shipHeading, docked);
    }
}

// ---------------------------------------------------------------------------
// 2D 文字 + HUD
// ---------------------------------------------------------------------------
#define HUD_AQUA_R 0.55f
#define HUD_AQUA_G 0.85f
#define HUD_AQUA_B 1.00f
#define HUD_YELL_R 1.00f
#define HUD_YELL_G 0.90f
#define HUD_YELL_B 0.20f

void drawText2D(float x, float y, const char *s, void *font)
{
    glRasterPos2f(x, y);
    for (const char *p = s; *p; ++p)
        glutBitmapCharacter(font, *p);
}

static float textWidth(void *font, const char *s)
{
    float w = 0.0f;
    for (const char *p = s; *p; ++p) w += (float)glutBitmapWidth(font, *p);
    return w;
}

static float seg(float x, float y, const char *s, int yellow, void *font)
{
    if (yellow) glColor3f(HUD_YELL_R, HUD_YELL_G, HUD_YELL_B);
    else        glColor3f(HUD_AQUA_R, HUD_AQUA_G, HUD_AQUA_B);
    glRasterPos2f(x, y);
    for (const char *p = s; *p; ++p) glutBitmapCharacter(font, *p);
    return x + textWidth(font, s);
}

void drawHUD(void)
{
    int w = g_winW, h = g_winH;
    void *F = GLUT_BITMAP_9_BY_15;
    char buf[256];

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, (double)w, 0.0, (double)h, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    if (g_state == ST_VIEW) {
        float x;

        x = 12.0f;
        x = seg(x, h - 26.0f, "Drag: rotate", 0, F);   x += 14;
        x = seg(x, h - 26.0f, "Wheel: zoom", 0, F);    x += 14;
        x = seg(x, h - 26.0f, "Click: select", 0, F);  x += 14;
        seg(x, h - 26.0f, "[E] GAME MODE (Earth)", 0, F);

        x = 12.0f;
        x = seg(x, h - 46.0f, "[O] Orbits",    g_orbitOn ? 1 : 0, F); x += 16;
        x = seg(x, h - 46.0f, "[L] Lighting",  g_lightOn ? 1 : 0, F); x += 16;
        x = seg(x, h - 46.0f, "[F] Wireframe", g_wire    ? 1 : 0, F); x += 16;
        x = seg(x, h - 46.0f, "[P] Pause",     (g_timeScale <= 0.0f) ? 1 : 0, F); x += 16;
        x = seg(x, h - 46.0f, "[+/-] Time",    (fabsf(g_timeScale - 1.0f) > 1e-3f) ? 1 : 0, F); x += 16;
        seg(x, h - 46.0f, "[R] Reset", 0, F);

        float eff = BASE_DAYS_PER_SEC * g_timeScale;
        if (eff <= 0.0001f)     sprintf(buf, "TIME: PAUSED");
        else if (eff >= 365.0f) sprintf(buf, "TIME: %.2f years/sec", eff / 365.0f);
        else                    sprintf(buf, "TIME: %.2f days/sec", eff);
        glColor3f(HUD_YELL_R, HUD_YELL_G, HUD_YELL_B);
        drawText2D(w - 220.0f, h - 30.0f, buf, F);

        if (g_selected >= 0 && g_selected < g_planetCount) {
            sprintf(buf, "Selected: %s", g_planets[g_selected].name);
            glColor3f(HUD_YELL_R, HUD_YELL_G, HUD_YELL_B);
            drawText2D(w * 0.5f - 60.0f, 34.0f, buf, F);
        } else {
            glColor3f(HUD_AQUA_R, HUD_AQUA_G, HUD_AQUA_B);
            drawText2D(w * 0.5f - 110.0f, 34.0f, "Left-click a planet to select", F);
        }
    }
    else if (g_state == ST_PREPARE) {
        seg(12.0f, h - 26.0f, "GAME MODE (top-down)   A/D turn   W thrust   S brake   J/K throttle   Right-drag pan   Wheel zoom", 0, F);
        sprintf(buf, "Docked at %s   -   Press ENTER to LAUNCH   -   E: exit to view", g_planets[g_dockPlanet].name);
        glColor3f(1.00f, 0.45f, 0.75f);
        drawText2D(w * 0.5f - 250.0f, h * 0.5f + 30.0f, buf, F);
    }
    else if (g_state == ST_FLY) {
        sprintf(buf, "SPEED: %.2f", g_shipSpeed);
        glColor3f(HUD_YELL_R, HUD_YELL_G, HUD_YELL_B);
        drawText2D(w - 190.0f, h - 30.0f, buf, F);
        sprintf(buf, "THROTTLE: %d / 5", g_shipThrottle);
        drawText2D(w - 190.0f, h - 50.0f, buf, F);

        seg(12.0f, h - 26.0f, "A/D turn   W thrust   S brake   J/K throttle   Right-drag pan   Wheel zoom   E exit", 0, F);

        int best = -1; float bd = 1e30f;
        for (int i = 0; i < g_planetCount; ++i) {
            if (g_planets[i].isSun) continue;
            float px, py, pz; planetPos(i, &px, &py, &pz);
            float dx = px - g_shipX, dz = pz - g_shipZ;
            float d = sqrtf(dx * dx + dz * dz);
            if (d < bd) { bd = d; best = i; }
        }
        if (best >= 0) {
            sprintf(buf, "Nearest: %s   dist %.1f", g_planets[best].name, bd);
            glColor3f(HUD_YELL_R, HUD_YELL_G, HUD_YELL_B);
            drawText2D(w * 0.5f - 100.0f, 34.0f, buf, F);
        }
    }
    else if (g_state == ST_LANDED) {
        sprintf(buf, "LANDED on %s   -   ENTER to launch again   -   E: exit to view", g_planets[g_dockPlanet].name);
        glColor3f(1.00f, 0.45f, 0.75f);
        drawText2D(w * 0.5f - 270.0f, h * 0.5f + 30.0f, buf, F);
    }

    if (g_msgTimer > 0.0f) {
        glColor3f(HUD_YELL_R, HUD_YELL_G, HUD_YELL_B);
        drawText2D(w * 0.5f - 150.0f, h - 92.0f, g_msg, F);
    }

    glEnable(GL_DEPTH_TEST);
    if (g_lightOn) glEnable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}
