// ============================================================================
// input.cpp  --  键盘 / 鼠标 / 滚轮回调，鼠标拾取
// ============================================================================
#include "common.h"

bool g_key[256] = { 0 };

void inputKeyboard(unsigned char key, int x, int y)
{
    g_key[key] = true;
    g_key[(unsigned char)tolower(key)] = true;

    switch (key) {
    case 27:   // ESC
        exit(0);
        break;

    case 'e': case 'E':
        if (g_state == ST_VIEW) gameEnterPrepare();
        else                    gameExitToView();
        break;

    case 13:   // Enter 发射
        if (g_state == ST_PREPARE || g_state == ST_LANDED) gameLaunch();
        break;

    case 'o': case 'O':  g_orbitOn = !g_orbitOn;  break;
    case 'l': case 'L':  g_lightOn = !g_lightOn;  break;
    case 'f': case 'F':  g_wire    = !g_wire;     break;

    case 'r': case 'R':   // 复位视角 + 取消选中
        g_camTheta = 45.0f; g_camPhi = 42.0f; g_camDist = 320.0f;
        g_selected = -1;
        g_topCX = 0.0f; g_topCZ = 0.0f; g_topZoom = 1.6f;
        break;

    case 'p': case 'P':
        g_timeScale = (g_timeScale > 0.0f) ? 0.0f : 1.0f;
        break;

    case '+': case '=':   // 时间加速（倍数）
        g_timeScale *= 1.5f;
        if (g_timeScale > 500.0f) g_timeScale = 500.0f;
        break;
    case '-':             // 时间减速
        g_timeScale /= 1.5f;
        if (g_timeScale < 0.05f) g_timeScale = 0.05f;
        break;
    }
}

void inputKeyboardUp(unsigned char key, int x, int y)
{
    g_key[key] = false;
    g_key[(unsigned char)tolower(key)] = false;
}

void inputSpecial(int key, int x, int y)
{
    switch (key) {
    case GLUT_KEY_LEFT:
        if (g_state == ST_VIEW) g_camTheta -= 5.0f; else g_topCX -= 6.0f / g_topZoom;
        break;
    case GLUT_KEY_RIGHT:
        if (g_state == ST_VIEW) g_camTheta += 5.0f; else g_topCX += 6.0f / g_topZoom;
        break;
    case GLUT_KEY_UP:
        if (g_state == ST_VIEW) g_camPhi += 3.0f; else g_topCZ -= 6.0f / g_topZoom;
        break;
    case GLUT_KEY_DOWN:
        if (g_state == ST_VIEW) g_camPhi -= 3.0f; else g_topCZ += 6.0f / g_topZoom;
        break;
    }
    g_camPhi = clampf(g_camPhi, 5.0f, 88.0f);
}


// 鼠标

static int s_drag = 0, s_moved = 0, s_lastX = 0, s_lastY = 0;
static int s_pan = 0;

void inputMouse(int button, int state, int x, int y)
{
    if (g_state == ST_VIEW) {
        if (button == GLUT_LEFT_BUTTON) {
            if (state == GLUT_DOWN) { s_drag = 1; s_moved = 0; s_lastX = x; s_lastY = y; }
            else {
                if (s_drag && !s_moved) g_selected = pickPlanet(x, y);
                s_drag = 0;
            }
        }
    } else {
        // 游戏俯视：右键拖动平移
        if (button == GLUT_RIGHT_BUTTON) {
            if (state == GLUT_DOWN) { s_pan = 1; s_lastX = x; s_lastY = y; }
            else s_pan = 0;
        }
    }
}

void inputMotion(int x, int y)
{
    if (g_state == ST_VIEW) {
        if (!s_drag) return;
        int dx = x - s_lastX, dy = y - s_lastY;
        s_lastX = x; s_lastY = y;
        if (abs(dx) + abs(dy) > 2) s_moved = 1;
        g_camTheta -= dx * 0.4f;
        g_camPhi   += dy * 0.3f;
        g_camPhi = clampf(g_camPhi, 5.0f, 88.0f);
    } else {
        if (!s_pan) return;
        int dx = x - s_lastX, dy = y - s_lastY;
        s_lastX = x; s_lastY = y;
        float aspect = (float)g_winW / (float)(g_winH ? g_winH : 1);
        float half   = 128.0f / g_topZoom;
        float wpx    = (2.0f * half * aspect) / (float)(g_winW ? g_winW : 1);
        float wpy    = (2.0f * half) / (float)(g_winH ? g_winH : 1);
        g_topCX -= dx * wpx;
        g_topCZ -= dy * wpy;
    }
}

void inputWheel(int wheel, int dir, int x, int y)
{
    if (g_state == ST_VIEW) {
        g_camDist -= dir * 14.0f;
        g_camDist = clampf(g_camDist, CAM_DIST_MIN, CAM_DIST_MAX);
    } else {
        if (dir > 0) g_topZoom *= 1.15f;
        else         g_topZoom /= 1.15f;
        g_topZoom = clampf(g_topZoom, 0.25f, 12.0f);
    }
}


// 选中对象

int pickPlanet(int mx, int my)
{
    if (g_state != ST_VIEW) return -1;

    setupCameraView();
    GLdouble mv[16], pj[16];
    GLint    vp[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, mv);
    glGetDoublev(GL_PROJECTION_MATRIX, pj);
    glGetIntegerv(GL_VIEWPORT, vp);

    int best = -1;
    double bestD2 = 1e30;

    for (int i = 0; i < g_planetCount; ++i) {
        float x, y, z;
        planetPos(i, &x, &y, &z);
        GLdouble sx, sy, sz;
        if (gluProject((GLdouble)x, (GLdouble)y, (GLdouble)z, mv, pj, vp, &sx, &sy, &sz) != GL_TRUE)
            continue;
        if (sz <= 0.0 || sz >= 1.0) continue;

        double wy = (double)vp[3] - sy;
        double dx = sx - (double)mx;
        double dy = wy - (double)my;
        double d2 = dx * dx + dy * dy;
        double thresh = 12.0 + g_planets[i].radius * 4.0;
        if (d2 < thresh * thresh && d2 < bestD2) { bestD2 = d2; best = i; }
    }
    return best;
}
