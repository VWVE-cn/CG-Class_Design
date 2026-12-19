// ============================================================================
// game.cpp  --  飞船游戏：状态切换、2D 物理、引力/碰撞捕获、边界、停靠跟随
// ============================================================================
#include "common.h"
#include <stdarg.h>

void setMsg(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_msg, sizeof(g_msg), fmt, ap);
    va_end(ap);
    g_msgTimer = 4.0f;
}

// 把飞船吸附到驻留星球表面，并记录相对偏移（之后跟随行星移动）
static void dockToPlanet(int idx, float outDistFactor)
{
    float px, py, pz;
    planetPos(idx, &px, &py, &pz);
    Planet &d = g_planets[idx];

    float len = sqrtf(px * px + pz * pz);
    float ox = (len > 1e-3f) ? px / len : 1.0f;
    float oz = (len > 1e-3f) ? pz / len : 0.0f;

    g_shipX = px + ox * d.radius * outDistFactor;
    g_shipZ = pz + oz * d.radius * outDistFactor;
    g_shipVX = g_shipVZ = 0.0f;
    g_shipSpeed = 0.0f;
    g_shipHeading = atan2f(oz, ox) * CG_RAD2DEG;

    g_dockOffX = g_shipX - px;
    g_dockOffZ = g_shipZ - pz;
}

void gameEnterPrepare(void)
{
    g_state = ST_PREPARE;
    g_shipThrottle = 1;
    g_ignoreCapture = g_dockPlanet;
    dockToPlanet(g_dockPlanet, 1.6f);
    setMsg("Docked at %s. Press ENTER to launch.", g_planets[g_dockPlanet].name);
}

void gameLaunch(void)
{
    if (g_state != ST_PREPARE && g_state != ST_LANDED) return;
    g_state = ST_FLY;
    float hd = g_shipHeading * CG_DEG2RAD;
    g_shipVX = cosf(hd) * 0.8f;
    g_shipVZ = sinf(hd) * 0.8f;
    g_shipSpeed = 0.8f;
    g_ignoreCapture = g_dockPlanet;
    setMsg("LAUNCHED from %s", g_planets[g_dockPlanet].name);
}

void gameExitToView(void)
{
    g_state = ST_VIEW;
    g_ignoreCapture = -1;
    g_msgTimer = 0.0f;
    g_selected = g_dockPlanet;
}

// 停靠/降落后，飞船随行星一起公转
void updateShipDocking(void)
{
    if (g_state != ST_PREPARE && g_state != ST_LANDED) return;
    float px, py, pz;
    planetPos(g_dockPlanet, &px, &py, &pz);
    g_shipX = px + g_dockOffX;
    g_shipZ = pz + g_dockOffZ;
    g_shipSpeed = 0.0f;
}

// ---------------------------------------------------------------------------
void gameUpdate(float dt)
{
    if (dt <= 0.0f) return;

    // 转向
    if (g_key['a']) g_shipHeading -= SHIP_TURN_RATE * dt;
    if (g_key['d']) g_shipHeading += SHIP_TURN_RATE * dt;
    while (g_shipHeading >= 360.0f) g_shipHeading -= 360.0f;
    while (g_shipHeading <    0.0f) g_shipHeading += 360.0f;

    // 档位
    if (g_key['j']) { if (g_shipThrottle < 5) g_shipThrottle++; g_key['j'] = false; }
    if (g_key['k']) { if (g_shipThrottle > 1) g_shipThrottle--; g_key['k'] = false; }

    float hd   = g_shipHeading * CG_DEG2RAD;
    float dirx = cosf(hd), dirz = sinf(hd);

    float ax = 0.0f, az = 0.0f;
    float thrust = SHIP_THRUST_UNIT * (float)g_shipThrottle;

    if (g_key['w']) { ax += dirx * thrust; az += dirz * thrust; }
    if (g_key['s']) {
        float sp = sqrtf(g_shipVX * g_shipVX + g_shipVZ * g_shipVZ);
        if (sp > 1e-3f) { ax -= g_shipVX / sp * thrust; az -= g_shipVZ / sp * thrust; }
    }

    // 引力（行星影响范围，太阳不算）
    for (int i = 0; i < g_planetCount; ++i) {
        if (g_planets[i].isSun) continue;
        float px, py, pz;
        planetPos(i, &px, &py, &pz);
        float dx = px - g_shipX, dz = pz - g_shipZ;
        float d2 = dx * dx + dz * dz;
        float range = g_planets[i].radius * GRAVITY_RANGE_FACTOR;
        if (d2 < range * range && d2 > 1e-4f) {
            float d = sqrtf(d2);
            ax += SHIP_GRAVITY_ACCEL * dx / d;
            az += SHIP_GRAVITY_ACCEL * dz / d;
        }
    }

    // 积分
    g_shipVX += ax * dt;
    g_shipVZ += az * dt;
    float sp = sqrtf(g_shipVX * g_shipVX + g_shipVZ * g_shipVZ);
    float maxS = SHIP_SPEED_UNIT * (float)g_shipThrottle;
    if (sp > maxS && sp > 1e-6f) { g_shipVX *= maxS / sp; g_shipVZ *= maxS / sp; sp = maxS; }
    g_shipX += g_shipVX * dt;
    g_shipZ += g_shipVZ * dt;
    g_shipSpeed = sp;

    // 边界
    float rr = sqrtf(g_shipX * g_shipX + g_shipZ * g_shipZ);
    if (rr > SHIP_BOUNDARY_R) {
        float s = SHIP_BOUNDARY_R / rr;
        g_shipX *= s; g_shipZ *= s;
        g_shipVX *= -0.3f; g_shipVZ *= -0.3f; g_shipSpeed *= 0.3f;
        setMsg("Asteroid belt - edge of the map");
    }

    // 太阳：直接坠毁，回到地球准备发射状态
    float dsun = sqrtf(g_shipX * g_shipX + g_shipZ * g_shipZ);
    if (dsun < g_planets[g_sunIndex].radius * 1.10f) {
        g_dockPlanet = g_earthIndex;
        gameEnterPrepare();
        setMsg("Crashed into the Sun! Respawned at Earth.");
        return;
    }

    // 离开发射星球足够远后恢复捕获
    if (g_ignoreCapture >= 0) {
        float px, py, pz;
        planetPos(g_ignoreCapture, &px, &py, &pz);
        float dx = px - g_shipX, dz = pz - g_shipZ;
        float lim = g_planets[g_ignoreCapture].radius * GRAVITY_RANGE_FACTOR * 1.5f;
        if (dx * dx + dz * dz > lim * lim) g_ignoreCapture = -1;
    }

    // 捕获判定：实体碰撞(任意速度) > 引力捕获(低速)
    for (int i = 0; i < g_planetCount; ++i) {
        if (g_planets[i].isSun) continue;
        if (i == g_ignoreCapture) continue;

        float px, py, pz;
        planetPos(i, &px, &py, &pz);
        float dx = px - g_shipX, dz = pz - g_shipZ;
        float d = sqrtf(dx * dx + dz * dz);
        float R = g_planets[i].radius;

        int collide = (d < R * COLLIDE_RANGE_FACTOR);
        int softCap = (d < R * CAPTURE_RANGE_FACTOR && g_shipSpeed <= SHIP_CAPTURE_SPEED);
        if (collide || softCap) {
            g_dockPlanet = i;
            g_state = ST_LANDED;
            dockToPlanet(i, 1.25f);
            setMsg(collide ? "IMPACT! Landed on %s" : "LANDED on %s", g_planets[i].name);
            return;
        }
    }
}
