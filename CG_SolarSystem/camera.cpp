// ============================================================================
// camera.cpp  --  观赏相机（绕选中天体、可贴近观察）与游戏俯视相机（平移+缩放）
// ============================================================================
#include "common.h"

float g_camTheta = 45.0f;
float g_camPhi   = 42.0f;
float g_camDist  = 320.0f;

float g_topCX = 0.0f, g_topCZ = 0.0f;
float g_topZoom = 1.6f;      // 默认稍微拉近一点

int   g_winW = WIN_W, g_winH = WIN_H;

// ---------------------------------------------------------------------------
// 观赏相机：若选中某天体则围绕它，否则围绕太阳（原点）
// ---------------------------------------------------------------------------
void setupCameraView(void)
{
    float aspect = (float)g_winW / (float)(g_winH ? g_winH : 1);

    // 观察目标
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
    float minDist = CAM_DIST_MIN;
    if (g_selected >= 0 && g_selected < g_planetCount) {
        planetPos(g_selected, &tx, &ty, &tz);
        minDist = g_planets[g_selected].radius * 1.15f;   // 不要钻进星球里
    }
    if (g_camDist < minDist) g_camDist = minDist;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, aspect, 0.1, 8000.0);

    float th = g_camTheta * CG_DEG2RAD;
    float ph = g_camPhi   * CG_DEG2RAD;
    float ex = tx + g_camDist * cosf(ph) * cosf(th);
    float ey = ty + g_camDist * sinf(ph);
    float ez = tz + g_camDist * cosf(ph) * sinf(th);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(ex, ey, ez, tx, ty, tz, 0.0, 1.0, 0.0);
}

// ---------------------------------------------------------------------------
// 俯视相机：正交，可平移(g_topCX/CZ)与缩放(g_topZoom)
// ---------------------------------------------------------------------------
void setupCameraTopDown(void)
{
    float aspect = (float)g_winW / (float)(g_winH ? g_winH : 1);
    float half = 128.0f / g_topZoom;              // 半高
    float hw   = half * aspect;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(g_topCX - hw, g_topCX + hw,
            g_topCZ - half, g_topCZ + half,
            -2000.0, 2000.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(g_topCX, 800.0, g_topCZ,
              g_topCX, 0.0, g_topCZ,
              0.0, 0.0, -1.0);
}

void reshape(int w, int h)
{
    if (h == 0) h = 1;
    g_winW = w;
    g_winH = h;
    glViewport(0, 0, w, h);
}
