// CG 课程设计：交互式太阳系模型+飞船小游戏
// ============================================================================
// main.cpp  --  全局变量定义、OpenGL 初始化、主循环、GLUT 回调注册
// ============================================================================
#include "common.h"

// ---------- 全局状态定义 ----------
GameState g_state       = ST_VIEW;
int   g_selected        = -1;
int   g_dockPlanet      = 3;
int   g_ignoreCapture   = -1;

float g_timeScale       = 1.0f;
float g_elapsed         = 0.0f;

bool  g_wire            = false;
bool  g_orbitOn         = true;
bool  g_lightOn         = true;    // 默认开启光照（有明暗/高光效果）
bool  g_starOn          = true;

float g_dockOffX = 0.0f, g_dockOffZ = 0.0f;   // 飞船相对驻留星球的偏移

float g_shipX = 0.0f, g_shipZ = 0.0f;
float g_shipVX = 0.0f, g_shipVZ = 0.0f;
float g_shipHeading = 0.0f;
int   g_shipThrottle = 1;
float g_shipSpeed = 0.0f;
char  g_msg[160] = "";
float g_msgTimer = 0.0f;


// OpenGL 一次性初始化（渲染状态）

void initGL(void)
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClearDepth(1.0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);          // 缩放后法线自动归一化

    // 0 号平行/点光
    GLfloat amb[4]  = { 0.22f, 0.22f, 0.26f, 1.0f };
    GLfloat dif[4]  = { 1.00f, 0.98f, 0.92f, 1.0f };
    GLfloat spec[4] = { 1.00f, 1.00f, 1.00f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT,  amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);

    // 颜色材质：让 glColor3f 直接控制漫反射/环境色
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat mspec[4] = { 0.55f, 0.55f, 0.55f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mspec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 28.0f);

    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}


// 每帧绘制

static int s_lastT = -1;
static int s_fpsT = 0, s_fpsCnt = 0;

void display(void)
{
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (s_lastT < 0) ? 0.0f : (now - s_lastT) / 1000.0f;
    s_lastT = now;
    if (dt > 0.1f) dt = 0.1f;     // 防止卡顿时物理爆炸
    if (dt < 0.0f) dt = 0.0f;

    if (g_msgTimer > 0.0f) g_msgTimer -= dt;
    g_elapsed += dt;

    if (g_state == ST_FLY) gameUpdate(dt);
    sceneUpdate(dt * g_timeScale);
    updateShipDocking();       // 停靠/降落时让飞船跟着行星公转

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (g_state == ST_VIEW) {
        setupCameraView();
        drawScene3D();
    } else {
        setupCameraTopDown();
        drawSceneTopDown();
    }
    
    drawHUD();
    glutSwapBuffers();

    // 标题栏帧率
    s_fpsCnt++;
    if (now - s_fpsT > 1000) {
        int span = (now - s_fpsT > 0) ? (now - s_fpsT) : 1;
        char t[96];
        sprintf(t, "%s   %d fps", WIN_TITLE, s_fpsCnt * 1000 / span);
        glutSetWindowTitle(t);
        s_fpsT = now;
        s_fpsCnt = 0;
    }
}

void idle(void)
{
    glutPostRedisplay();
}


// 主函数

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(80, 60);
    glutCreateWindow(WIN_TITLE);

    initGL();
    sceneInit();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(inputKeyboard);
    glutKeyboardUpFunc(inputKeyboardUp);
    glutSpecialFunc(inputSpecial);
    glutMouseFunc(inputMouse);
    glutMotionFunc(inputMotion);
    glutMouseWheelFunc(inputWheel);
    glutIdleFunc(idle);

    printf("=====================================================\n");
    printf(" Solar System - CG Course Design\n");
    printf(" View mode : drag=rotate  wheel=zoom  click=select  E=earth\n");
    printf("            O=orbits L=light F=wire P=pause +/-=time R=reset\n");
    printf(" Game mode : A/D=turn W=thrust S=brake J/K=throttle\n");
    printf("            ENTER=launch   E=exit to view   ESC=quit\n");
    printf("=====================================================\n");

    glutMainLoop();
    return 0;
}
