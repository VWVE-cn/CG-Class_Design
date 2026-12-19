// ============================================================================
// common.h  --  公共头文件：全局状态、常量、数据结构、函数声明
// CG 课程设计：交互式太阳系
// ============================================================================
#ifndef COMMON_H
#define COMMON_H

#include <GL/freeglut.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ---------- 数学常量 ----------
#define CG_PI        3.14159265358979f
#define CG_DEG2RAD   (CG_PI / 180.0f)
#define CG_RAD2DEG   (180.0f / CG_PI)

// ---------- 窗口 ----------
#define WIN_W 1280
#define WIN_H 800
#define WIN_TITLE "Solar System - CG Course Design"

// ---------- 时间基准 ----------
// 1 秒真实时间 = BASE_DAYS_PER_SEC 个"太阳系日"（默认速度，可被 +/- 调整）
#define BASE_DAYS_PER_SEC 4.0f

// ---------- 天体 ----------
#define MAX_PLANETS 12

struct Planet {
    const char *name;    // 英文名（屏幕位图字体只支持 ASCII）
    float orbitR;        // 轨道半径
    float radius;        // 天体半径
    float cr, cg, cb;    // 颜色
    float periodDays;    // 真实公转周期（天），角速度由它反推
    float spinSpeed;     // 自转角速度（度/秒，视觉效果用）
    float angle;         // 当前公转角度（度）
    float spin;          // 当前自转角度（度）
    int   hasRing;
    float ringIn, ringOut;
    int   parent;        // 父天体下标（-1 绕太阳）
    int   isSun;
};

extern Planet g_planets[MAX_PLANETS];
extern int    g_planetCount;
extern int    g_sunIndex;
extern int    g_earthIndex;

// ---------- 游戏状态 ----------
enum GameState { ST_VIEW = 0, ST_PREPARE, ST_FLY, ST_LANDED };

extern GameState g_state;
extern int   g_selected;
extern int   g_dockPlanet;
extern int   g_ignoreCapture;

// ---------- 时间 ----------
extern float g_timeScale;

// ---------- 渲染开关 ----------
extern bool g_wire;
extern bool g_orbitOn;
extern bool g_lightOn;
extern bool g_starOn;

// ---------- 观赏相机（球坐标，绕选中天体） ----------
#define CAM_DIST_MIN    2.0f
#define CAM_DIST_MAX 4000.0f
extern float g_camTheta;
extern float g_camPhi;
extern float g_camDist;

// ---------- 游戏俯视相机（平移 + 缩放） ----------
extern float g_topCX, g_topCZ;   // 视野中心（世界 XZ）
extern float g_topZoom;          // 缩放倍数（越大越近）

// ---------- 窗口尺寸 ----------
extern int g_winW, g_winH;

// ---------- 飞船 ----------
#define SHIP_TURN_RATE      100.0f   // 转向角速度（度/秒）
#define SHIP_THRUST_UNIT      1.4f   // 每档推力
#define SHIP_SPEED_UNIT       3.0f   // 每档最高速度（5 档 => 15）
#define SHIP_GRAVITY_ACCEL    0.6f   // 引力加速度
#define SHIP_CAPTURE_SPEED    3.0f   // <= 此速率才可能被"引力捕获"
#define GRAVITY_RANGE_FACTOR  2.20f  // 引力影响半径 = 半径 x 该系数（最大）
#define CAPTURE_RANGE_FACTOR  1.55f  // 引力捕获判定半径（中等）
#define COLLIDE_RANGE_FACTOR  1.05f  // 实体碰撞半径（最小，碰到立即捕获）
#define SHIP_BOUNDARY_R     118.0f   // 可到达边界
#define SHIP_DRAW_SCALE       1.44f  // 飞船绘制放大倍数（原 2.4 的 60%）

extern float g_shipX, g_shipZ;
extern float g_shipVX, g_shipVZ;
extern float g_shipHeading;
extern int   g_shipThrottle;
extern float g_shipSpeed;
extern char  g_msg[160];
extern float g_msgTimer;

extern float g_dockOffX, g_dockOffZ;   // 飞船相对驻留星球的偏移

extern bool  g_key[256];

// ---------- 函数 ----------
void  initGL(void);
void  display(void);
void  reshape(int w, int h);
void  idle(void);

void  sceneInit(void);
void  sceneUpdate(float dt);
void  planetPos(int i, float *x, float *y, float *z);

void  setupCameraView(void);
void  setupCameraTopDown(void);

void  drawScene3D(void);
void  drawSceneTopDown(void);
void  drawPlanetAndRing(int i);
void  drawSunGlow(float r);
void  drawStarfield(void);
void  drawAsteroidBelt(void);
void  drawOrbits(void);
void  drawShip(float x, float z, float heading, int docked);
void  drawHUD(void);
void  drawText2D(float x, float y, const char *s, void *font);

void  inputKeyboard(unsigned char key, int x, int y);
void  inputKeyboardUp(unsigned char key, int x, int y);
void  inputSpecial(int key, int x, int y);
void  inputMouse(int button, int state, int x, int y);
void  inputMotion(int x, int y);
void  inputWheel(int wheel, int dir, int x, int y);
int   pickPlanet(int mx, int my);

void  gameEnterPrepare(void);
void  gameLaunch(void);
void  gameExitToView(void);
void  gameUpdate(float dt);
void  updateShipDocking(void);
void  setMsg(const char *fmt, ...);

float clampf(float v, float a, float b);
float frand01(unsigned int *seed);

#endif // COMMON_H
