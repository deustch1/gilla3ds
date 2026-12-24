/* ===========================================================================
 *  BACKROOMS MONSTER TAG 3DS  -  Gorilla-Tag-style movement + monster rounds
 *  New 3DS (.3dsx).  C + devkitARM + libctru + citro3d.  Everything is made in
 *  code (no asset files).  Fixed 1/60 s physics, stereoscopic 3D (3D slider).
 *
 *  THE GAME
 *    A three-storey backrooms: yellow maze, a tall atrium, a two-storey hall,
 *    ramps up to a mezzanine and a tower, and small crawl holes through walls.
 *    You + 5 bots.  Every round one random player is the MONSTER.
 *    Monster: grab a runner and HOLD them (that is safe).  To RIP them apart
 *             you must hold with BOTH hands and pull your arms apart: the body stretches out
 *             like taffy between your hands, then tears in two (head + chest / belly).
 *             Or swing your arms and LET GO to THROW them like a ball.
 *             WHERE you grab matters: hold the HEAD in one hand and the body in the other and pull = the head comes off;
 *             grab an ARM and pull = the arm comes off (they live on, but can never use that arm again);
 *             body in both hands and pull = they tear in half like before.
 *    Runner:  survive until the timer runs out.
 *    Bots use the same arms / grabbing / ripping as you (a virtual controller), but
 *             their body simply walks: runners always flee, the monster always chases.
 *    Everybody wears the same gorilla model: barrel chest + belly, head with brow, ears and a
 *             painted face, thick jointed arms, round fists.  The monster is bigger with an angry face.
 *             Detail drops with distance (and when the game struggles) so a crowd stays cheap.
 *
 *  ONLINE  (start menu: ONLINE / OFFLINE)
 *    Online = a free Cloudflare server (see server/worker.js), up to 6 real players, no bots.
 *    The server runs the round clock and picks the monster; every 3DS runs its own body.
 *    Type your server name once in the game (ONLINE > SET SERVER NAME) or in DEFAULT_SERVER_HOST below.
 *    Does its own TLS with the mbedtls library (devkitPro package 3ds-mbedtls; see the Makefile and build.yml).
 *
 *  THE HANGOUT  (this is where ONLINE starts: the game connects by itself at start-up)
 *    A brick room with a lounge (couches + table), a shop counter, platforms to climb on and a PORTAL.  It is only a place
 *    to hang out: nothing in there is a game mode.  Everybody online is in the same room and sees and hears everybody else.
 *    Walk into the MONSTER TAG portal to join the queue (walk in again to leave it).  When 2 or more people are queued a
 *    short countdown starts and the round begins in the backrooms for the queued players only; everybody else stays in
 *    the hangout.  When the round is over everybody is back in the hangout.  If the connection fails, the old ONLINE /
 *    OFFLINE menu is shown (OFFLINE = the game against 5 bots, no hangout).
 *
 *  COINS + SHOP  (offline and online)
 *    Win a round (runner OR monster) = COINS_ROUND_WIN coins.  Every person you rip apart as the monster = COINS_KILL coins.
 *    Coins are saved on the SD card (sdmc:/gt3ds_wallet.bin).  In the HANGOUT, walk onto the mat in front of the SHOP counter
 *    and press Y: the camera swings round to show your gorilla, pick HATS or FACE items, A (or a second tap) buys / wears them.
 *    What you wear is sent inside your pose (spare byte 7), so everybody online sees it.  The server needs no change.
 *
 *  VOICE CHAT  (online only, like Gorilla Tag: just talk)
 *    The microphone is open all the time (nothing is sent while you are quiet).  Tap the green MIC button in the
 *    top bar of the bottom screen (or MUTE MIC in the pause menu) to mute / unmute.  Voices are positional: people
 *    near you are loud, people far away are quiet, and you hear which side they are on.
 *    Hearing others needs sdmc:/3ds/dspfirm.cdc on the SD card (the usual DSP firmware dump for homebrew).
 *
 *  SOUND EFFECTS  (offline and online)
 *    Everything is made in code (no sound files).  Your hands make a different sound on carpet, wallpaper walls
 *    and concrete (like the grass / wood / stone sounds in Gorilla Tag), landing and body hits make a thud,
 *    a rip makes a wet splatter, and pulling a held person apart makes a rubber stretching squeak.
 *    Sounds need sdmc:/3ds/dspfirm.cdc on the SD card (same file as the voice chat).  Without it the game is just silent.
 *    The master volume is SFX_VOLUME in the sound section.
 *
 *  CONTROLS
 *    Gyro ................ look.   SELECT = recenter,  hold SELECT 1.5 s = calibrate gyro
 *    D-Pad Left/Right .... turn            D-Pad Up/Down .... look up / down
 *    X ................... JUMP (while standing on something)   Y = toggle AUTO-RESET arms
 *    Scheme 1 DUAL-STICK  : Circle Pad = left hand X/Z, C-Stick = right hand X/Z
 *    Scheme 2 PAD+TOUCH   : Circle Pad = left hand, touch screen = right hand
 *    Scheme 3 ALT-TOUCH   : touch LEFT half = left hand, RIGHT half = right hand
 *    L / ZL = left hand up / down     R / ZR = right hand up / down
 *    L + ZL together (or within a few frames) = LEFT hand grab toggle (the arm does not move); R + ZR = RIGHT hand
 *    (old 3DS: L / R hold that hand down; a press also toggles grab if something is in reach).  A / B only grab in the walking styles.
 *                          (grab = hang on a surface, pick up a football, or (monster) hold a runner)
 *    Y ................... toggle arm mode (on the shop mat: open the shop)      START ... pause menu (OFFLINE: RESPAWN is in there)
 *    Touch screen ........ settings menu (in touch schemes tap SETTINGS / CLOSE)
 *
 *  MOVEMENT STYLES   (menu > MOVE tab)
 *    ARM PUSH   : the classic Gorilla-Tag way (push off walls and floors with your hands).
 *    STICK WALK : Circle Pad walks, C-Stick looks (SWAPPED sticks = left-handed).  Gyro + D-Pad also look.
 *    D-PAD WALK : D-Pad walks, C-Stick / Circle Pad looks.
 *    FAIRNESS   : every walking style is the SAME body the bots use: same top speed (runner / monster), same
 *                 look-speed cap, the same X jump for all, no climbing, no flying, little air control, and the same arm
 *                 reach / arm speed.  A / B = grab (toggle), L / ZL = pull the held person apart.
 *                 ONLINE: arm reach and arm speed are fixed to 1.0x for everybody.
 *
 *  OLD 3DS (O3DS) MODE   (auto-detected, or force it: menu > INPUT > CONSOLE)
 *    An old 3DS has no C-Stick and no ZL / ZR, so in this mode:
 *    Circle Pad / touch screen aim the hands, L = left hand DOWN, R = right hand DOWN (a press near something grabbable
 *    also toggles that hand's grab), arm AUTO-RESET is always on (hands rest at the ready height).
 *    The menu only shows the settings an old 3DS can actually use.
 *
 *  WORLD UNITS: 1.0 = 1 metre.  +Y is up.  Yaw 0 looks toward -Z.
 *
 *  If the on-screen text ever looks upside-down on the top screen, change
 *  TEXT_FLIP_V below from 0 to 1 (and back if that makes it worse).
 * =========================================================================== */

#include <3ds.h>
#include <citro3d.h>

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The New 3DS C-Stick / ZL / ZR come from the "irrst" service on most libctru
 * versions.  Use it when the header exists, otherwise fall back to HID. */
#if defined(__has_include)
#  if __has_include(<3ds/services/irrst.h>)
#    include <3ds/services/irrst.h>
#    define HAVE_IRRST 1
#  endif
#endif
#ifndef HAVE_IRRST
extern void hidCstickRead(circlePosition *pos) __attribute__((weak));
#endif

/* ---- Online play talks to the Cloudflare server over TLS.  The game tries several ways of making the secure link
 * one after the other (its own TLS with the "mbedtls" library = devkitPro package 3ds-mbedtls, and the 3DS's own
 * service).  If a library is missing, everything still works but ONLINE skips that way (OFFLINE is never affected). ---- */
#ifndef MBEDTLS_ALLOW_PRIVATE_ACCESS
#  define MBEDTLS_ALLOW_PRIVATE_ACCESS        /* lets the error screen read how far the handshake got */
#endif
#if defined(__has_include)
#  if __has_include(<mbedtls/ssl.h>) && __has_include(<mbedtls/ctr_drbg.h>)
#    include <mbedtls/version.h>
#    if MBEDTLS_VERSION_MAJOR < 4
#      define HAVE_MBEDTLS 1
#    endif
#  endif
#endif
#ifdef HAVE_MBEDTLS
#  include <mbedtls/ssl.h>
#  include <mbedtls/ctr_drbg.h>
#  if MBEDTLS_VERSION_MAJOR >= 3
#    include <psa/crypto.h>
#  endif
#endif
/* ... and as one more way of connecting, the 3DS's own secure-connection service (part of libctru, nothing to install) */
#if defined(__has_include)
#  if __has_include(<3ds/services/sslc.h>)
#    include <3ds/services/sslc.h>
#    define HAVE_SSLC 1
#  endif
#endif
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

/* Compiled vertex shader (Makefile: picasso + bin2s from source/vshader.v.pica) */
extern const u8  vshader_shbin[];
extern const u32 vshader_shbin_size;

#ifndef SAVE_PATH
#define SAVE_PATH "sdmc:/gt3ds_save.bin"
#endif

#define TEXT_FLIP_V 0

/* The version of THIS build.  Every time you publish a new .cia, add 1 here AND add 1 to LATEST_VERSION in server/worker.js.
 * Players whose game is older than the server's number see "NEW UPDATE AVAILABLE". */
#define GAME_VERSION 9

#define UPDATE_TMP_PATH   "sdmc:/gt3ds_update.cia"      /* the in-game updater downloads the .cia here, installs it, then deletes it */

/* ---- ONLINE PLAY ------------------------------------------------------------------------
 * Put the name of your Cloudflare server here (no https://), for example
 *     #define DEFAULT_SERVER_HOST "gilla3ds-server.yourname.workers.dev"
 * or leave it "" and type it inside the game instead (ONLINE > SET SERVER).  The name you type
 * in the game is remembered on the SD card in sdmc:/gt3ds_server.txt and wins over this line. */
#define DEFAULT_SERVER_HOST "gilla3ds-server.ammogus123456.workers.dev"
static char g_roomCode[8] = "";      /* private room code (empty = public rooms) */
#ifndef SERVER_PATH
#define SERVER_PATH "sdmc:/gt3ds_server.txt"
#endif

/* ---------------------------------------------------------------------------
 *  TUNING CONSTANTS  (safe to play with)
 * ------------------------------------------------------------------------- */
#define DT                 (1.0f / 60.0f)
#define PI_F               3.14159265f
#define DEG2RAD            (PI_F / 180.0f)
#define GRAVITY            9.8f

#define BODY_R             0.36f    /* body collision sphere                 */
#define EYE_UP             0.12f    /* camera height above body centre       */
#define SHOULDER_X         0.24f    /* shoulder sideways offset              */
#define SHOULDER_Y        (-0.12f)  /* shoulder height relative to body      */
#define ARM_REACH          0.85f    /* base radius of the reach sphere       */
#define HAND_R             0.11f    /* hand collision radius                 */
#define HAND_MAX_SPEED     8.0f     /* m/s an arm can physically move        */
#define ARM_SMOOTH_T       0.07f    /* arm smoothing time (s): higher = floatier */
#define ARM_GATE           0.012f   /* stick changes smaller than this are ignored */
#define Y_RATE             8.0f     /* shoulder-trigger rate (axis units/s)  */
#define READY_Y            0.15f    /* AUTO-RESET: "ready" hand height       */
#define MAX_BODY_SPEED     14.0f    /* hard speed cap                        */
#define PUSH_GAIN          1.35f    /* arm push power: 1.0 = old strength, higher = each swing launches you faster */
#define PUSH_MAX_SPEED     6.5f     /* most speed ONE arm push can give you (m/s, soft cap).
                                       lower = calmer movement, higher = more launchy.   */
#define PUSH_TOLERANCE     0.15f    /* hand counts as pushing if v.n <= this */
#define LAUNCH_SMOOTH      0.5f     /* take-off velocity smoothing (0..1)    */
#define BODY_FLOOR_FRICTION 2.0f    /* 1/s, body resting on a surface        */
#define PLANTED_FRICTION   1.5f     /* 1/s, hand dragging a surface (free)   */
#define SUPPORT_NY         0.5f     /* surfaces this flat can hold you up    */
#define WALL_DRAG          0.35f    /* per-frame drag from one wall contact  */
#define WALL_BOUNCE        0.25f    /* how hard a wall slap pushes you away  */
#define ELBOW_R            0.055f   /* drawn elbow joint radius              */
#define BOT_ACCEL_T        0.10f    /* bots: time (s) to reach their walking speed */
#define WALK_RUN_SPEED     3.5f     /* top walking speed of a runner (bots AND every walking style) */
#define WALK_MONSTER_SPEED 3.9f     /* top walking speed of the monster                             */

#define JUMP_SPEED         4.6f     /* X jump: take-off speed in m/s (about 1 m high). The same for everybody. */
#define JUMP_LOCK_T        0.15f    /* after a jump the hands can not cancel it for this long (s) */

#define GYRO_RAW_PER_DPS   14.375f
#define GYRO_DEADZONE_DPS  1.0f
#define DPAD_TURN_DPS      100.0f
#define DPAD_PITCH_DPS     70.0f

#define CPAD_FULL          150.0f   /* Circle Pad raw full scale             */
#define CPAD_BOOST         0.15f    /* quadratic boost strength (pad)        */
#define CSTICK_FULL        95.0f    /* C-Stick is stiff: reach 1.0 sooner    */

#define STEREO_IOD_MAX     0.06f    /* eye separation at full 3D slider      */
#define STEREO_FOCAL       1.2f     /* zero-parallax distance (metres)       */

#define SKY_COLOR          0x2A2410FF   /* only visible if something goes wrong */
#define UI_BG_COLOR        0x0E0C08FF
#define DISPLAY_TRANSFER_FLAGS \
	(GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | \
	GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | \
	GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

/* ---------------------------------------------------------------------------
 *  Small math library (plain floats, no dependencies)
 * ------------------------------------------------------------------------- */
typedef struct { float x, y, z; } V3;
typedef struct { float m[4][4]; } M4;           /* row-major, column vectors */

static inline V3 v3(float x, float y, float z) { V3 r = { x, y, z }; return r; }
static inline V3 v3add(V3 a, V3 b)  { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 v3sub(V3 a, V3 b)  { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 v3mul(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline float v3dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 v3cross(V3 a, V3 b)
{
	return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float v3len(V3 a) { return sqrtf(v3dot(a, a)); }
static inline V3 v3norm(V3 a)
{
	float l = v3len(a);
	return (l > 1e-6f) ? v3mul(a, 1.0f / l) : v3(0, 0, 0);
}
static inline V3 v3clamp(V3 a, float maxLen)
{
	float l = v3len(a);
	return (l > maxLen && l > 1e-6f) ? v3mul(a, maxLen / l) : a;
}
/* Soft speed limit: slow movements pass through 1:1, fast ones flatten out toward
 * maxLen and never go past it (so a hard swing can not fling you across the map). */
static inline V3 v3soft(V3 a, float maxLen)
{
	float l = v3len(a);
	return (l > 1e-4f) ? v3mul(a, (maxLen * tanhf(l / maxLen)) / l) : a;
}
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float signf(float v) { return v < 0.0f ? -1.0f : 1.0f; }
static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float wrap_pi(float a)
{
	while (a > PI_F) a -= 2.0f * PI_F;
	while (a < -PI_F) a += 2.0f * PI_F;
	return a;
}

static M4 m4_mul(const M4 *a, const M4 *b)
{
	M4 r;
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++) {
			float s = 0.0f;
			for (int k = 0; k < 4; k++) s += a->m[i][k] * b->m[k][j];
			r.m[i][j] = s;
		}
	return r;
}

static M4 m4_identity(void)
{
	M4 r;
	memset(&r, 0, sizeof(r));
	for (int i = 0; i < 4; i++) r.m[i][i] = 1.0f;
	return r;
}

/* Model matrix from three basis vectors (already scaled) and a translation */
static M4 m4_basis(V3 ax, V3 ay, V3 az, V3 t)
{
	M4 r = m4_identity();
	r.m[0][0] = ax.x; r.m[1][0] = ax.y; r.m[2][0] = ax.z;
	r.m[0][1] = ay.x; r.m[1][1] = ay.y; r.m[2][1] = ay.z;
	r.m[0][2] = az.x; r.m[1][2] = az.y; r.m[2][2] = az.z;
	r.m[0][3] = t.x;  r.m[1][3] = t.y;  r.m[2][3] = t.z;
	return r;
}

static void m4_to_c3d(const M4 *in, C3D_Mtx *out)
{
	for (int i = 0; i < 4; i++) {
		out->r[i].x = in->m[i][0];
		out->r[i].y = in->m[i][1];
		out->r[i].z = in->m[i][2];
		out->r[i].w = in->m[i][3];
	}
}

static M4 m4_from_c3d(const C3D_Mtx *in)
{
	M4 r;
	for (int i = 0; i < 4; i++) {
		r.m[i][0] = in->r[i].x;
		r.m[i][1] = in->r[i].y;
		r.m[i][2] = in->r[i].z;
		r.m[i][3] = in->r[i].w;
	}
	return r;
}

/* Camera: yaw 0 looks toward -Z, positive yaw turns left, positive pitch looks up */
static M4 make_view(V3 eye, float yaw, float pitch)
{
	float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
	V3 f = v3(-sy * cp, sp, -cy * cp);
	V3 r = v3(cy, 0.0f, -sy);
	V3 u = v3cross(r, f);
	M4 m = m4_identity();
	m.m[0][0] = r.x;  m.m[0][1] = r.y;  m.m[0][2] = r.z;  m.m[0][3] = -v3dot(r, eye);
	m.m[1][0] = u.x;  m.m[1][1] = u.y;  m.m[1][2] = u.z;  m.m[1][3] = -v3dot(u, eye);
	m.m[2][0] = -f.x; m.m[2][1] = -f.y; m.m[2][2] = -f.z; m.m[2][3] = v3dot(f, eye);
	return m;
}

/* Rotate a vector from a yaw-only frame (x right, y up, z forward) into world axes. */
static V3 yaw_rot(V3 l, float yaw)
{
	float c = cosf(yaw), s = sinf(yaw);
	return v3(l.x * c - l.z * s, l.y, -l.x * s - l.z * c);
}

/* the opposite: world vector -> yaw frame (this rotation is its own inverse) */
static V3 yaw_unrot(V3 w, float yaw) { return yaw_rot(w, yaw); }

/* ---------------------------------------------------------------------------
 *  Settings (edited from the bottom-screen menu, saved to the SD card)
 * ------------------------------------------------------------------------- */
enum { SCHEME_DUAL, SCHEME_PADTOUCH, SCHEME_ALTTOUCH, NUM_SCHEMES };
enum { DPAD_SMOOTH, DPAD_SNAP45, DPAD_SNAP90 };
enum { FOV_NORMAL, FOV_WIDE, FOV_DYNAMIC };
enum { CONSOLE_AUTO, CONSOLE_NEW, CONSOLE_OLD };
enum { MOVE_ARMS, MOVE_STICKS, MOVE_DPAD };

typedef struct {
	int armSpeed;    /* 0..6  -> 0.50x .. 2.00x (0.25 steps) */
	int armReach;    /* 0..6  -> 0.8x .. 1.4x   (0.1 steps)  */
	int csBoost;     /* 0..6  -> 1.00x .. 2.50x (0.25 steps) */
	int deadzone;    /* 0..5  -> 0.05 .. 0.30   (0.05 steps) */
	int gyro;        /* 0..8  -> 0.0x (OFF) .. 2.0x          */
	int scheme;      /* SCHEME_*                              */
	int autoReset;   /* 0 MANUAL, 1 AUTO-RESET                */
	int stickSwap;   /* 0 NORMAL, 1 SWAPPED                   */
	int dpadMode;    /* DPAD_*                                */
	int fovMode;     /* FOV_*                                 */
	int furSkin;     /* 0..5                                  */
	int console;     /* CONSOLE_*  (AUTO / NEW 3DS / OLD 3DS)  */
	int moveStyle;   /* MOVE_*  (ARM PUSH / STICK WALK / D-PAD WALK) */
	int lookSpeed;   /* 0..6  -> 70 .. 190 degrees/s for stick look */
	int invertY;     /* 0 NORMAL, 1 INVERTED (stick look up / down) */
} Settings;

static Settings g_set = { 2, 2, 3, 1, 4, SCHEME_DUAL, 0, 0, DPAD_SMOOTH, FOV_NORMAL, 0, CONSOLE_AUTO, MOVE_ARMS, 3, 0 };
static bool g_saveDirty = false;
static int  g_saveDelay = 0;
static char g_saveStatus[32] = "SAVE: --";

static bool  g_online = false;      /* playing an online game (no bots)  */
/* ONLINE the arm reach and arm speed are the same for everybody (1.0x), so nobody gets an edge from a setting */
static float st_armSpeed(void)  { return g_online ? 1.0f : 0.50f + 0.25f * (float)g_set.armSpeed; }
static float st_reach(void)     { return g_online ? 1.0f : 0.80f + 0.10f * (float)g_set.armReach; }
static float st_csBoost(void)   { return 1.00f + 0.25f * (float)g_set.csBoost; }
static float st_deadzone(void)  { return 0.05f + 0.05f * (float)g_set.deadzone; }
static float st_gyro(void)      { return 0.25f * (float)g_set.gyro; }
static float st_lookdps(void)   { return 70.0f + 20.0f * (float)g_set.lookSpeed; }
static bool  walk_style(void)   { return g_set.moveStyle != MOVE_ARMS; }

static void mark_dirty(void) { g_saveDirty = true; g_saveDelay = 24; }

/* ---- Old 3DS (O3DS) mode ----------------------------------------------------
 * g_hwOld   : this really is an old 3DS (found out at start-up)
 * g_o3ds    : O3DS mode is active - the hardware is old, or CONSOLE was set to OLD 3DS
 * g_irrstOn : the New 3DS input service (C-Stick, ZL, ZR) is running
 * The saved settings are never rewritten by this mode, so switching back keeps them. */
static bool g_hwOld = false;
static bool g_o3ds = false;
static bool g_irrstOn = false;

static void apply_console_mode(void)
{
	g_o3ds = (g_set.console == CONSOLE_OLD) || (g_set.console == CONSOLE_AUTO && g_hwOld);
}
static int  base_scheme(void)   { return (g_o3ds && g_set.scheme == SCHEME_DUAL) ? SCHEME_PADTOUCH : g_set.scheme; }
/* the walking styles do not use the touch screen for the arms, so the bottom screen shows the menu all the time */
static int  eff_scheme(void)    { return walk_style() ? SCHEME_DUAL : base_scheme(); }
static bool eff_autoReset(void) { return g_o3ds || g_set.autoReset != 0; }

#define SAVE_MAGIC   0x33445447u      /* "GTD3" */
#define SAVE_VERSION 4u
#define SAVE_FIELDS  15
#define SAVE_FIELDS_V3 12             /* version 3 saves (before the movement styles) still load */
#define SAVE_FIELDS_V2 11             /* version 2 saves (before CONSOLE existed) still load */
#define SAVE_WORDS   (2 + SAVE_FIELDS + 1)

static const int k_setMax[SAVE_FIELDS] = { 6, 6, 6, 5, 8, 2, 1, 1, 2, 2, 5, 2, 2, 6, 1 };

static int *setting_slot(int i)
{
	switch (i) {
	case 0: return &g_set.armSpeed;  case 1: return &g_set.armReach;
	case 2: return &g_set.csBoost;   case 3: return &g_set.deadzone;
	case 4: return &g_set.gyro;      case 5: return &g_set.scheme;
	case 6: return &g_set.autoReset; case 7: return &g_set.stickSwap;
	case 8: return &g_set.dpadMode;  case 9: return &g_set.fovMode;
	case 10: return &g_set.furSkin;
	case 11: return &g_set.console;
	case 12: return &g_set.moveStyle;
	case 13: return &g_set.lookSpeed;
	default: return &g_set.invertY;
	}
}

static u32 save_check(const u32 *p, size_t words)
{
	u32 c = 0x9E3779B9u;
	for (size_t i = 0; i < words; i++) c = (c * 31u) ^ p[i];
	return c;
}

static void save_game(void)
{
	u32 s[SAVE_WORDS];
	memset(s, 0, sizeof(s));
	s[0] = SAVE_MAGIC;
	s[1] = SAVE_VERSION;
	for (int i = 0; i < SAVE_FIELDS; i++) s[2 + i] = (u32)*setting_slot(i);
	s[2 + SAVE_FIELDS] = save_check(s, 2 + SAVE_FIELDS);
	FILE *f = fopen(SAVE_PATH, "wb");
	if (!f) { snprintf(g_saveStatus, sizeof(g_saveStatus), "NO SD CARD"); return; }
	size_t n = fwrite(s, sizeof(s), 1, f);
	fclose(f);
	snprintf(g_saveStatus, sizeof(g_saveStatus), n == 1 ? "SAVED" : "SAVE FAILED");
	g_saveDirty = false;
}

static void load_game(void)
{
	FILE *f = fopen(SAVE_PATH, "rb");
	if (!f) { snprintf(g_saveStatus, sizeof(g_saveStatus), "NEW SAVE"); return; }
	u32 s[SAVE_WORDS];
	memset(s, 0, sizeof(s));
	size_t bytes = fread(s, 1, sizeof(s), f);
	fclose(f);
	int nf = -1;                                   /* how many settings this file holds */
	if (bytes == sizeof(s) && s[1] == SAVE_VERSION) nf = SAVE_FIELDS;
	else if (bytes == (size_t)(2 + SAVE_FIELDS_V3 + 1) * 4u && s[1] == 3u) nf = SAVE_FIELDS_V3;
	else if (bytes == (size_t)(2 + SAVE_FIELDS_V2 + 1) * 4u && s[1] == 2u) nf = SAVE_FIELDS_V2;
	if (s[0] != SAVE_MAGIC || nf < 0 || s[2 + nf] != save_check(s, (size_t)(2 + nf))) {
		snprintf(g_saveStatus, sizeof(g_saveStatus), "BAD SAVE IGNORED");
		return;
	}
	for (int i = 0; i < nf; i++)
		if (s[2 + i] <= (u32)k_setMax[i]) *setting_slot(i) = (int)s[2 + i];
	snprintf(g_saveStatus, sizeof(g_saveStatus), "SETTINGS LOADED");
}

/* which screen the game is on: the start menu, the "connecting" screen, or the game itself */
enum { SC_MENU, SC_CONNECT, SC_GAME };
static int  g_scene = SC_MENU;
static char g_menuNote[80] = "";             /* a message shown on the start menu */
static char g_playerName[16] = "";           /* the name you chose: it floats above your head for everybody online (max 12 letters) */
static bool g_paused = false;                /* the pause menu is open (in a game, online or offline) */
static bool g_friendsOpen = false;           /* the FRIENDS screen (from the pause menu) */
static bool g_infoOpen = false;              /* the NETWORK INFO screen is open (menu, connect screen or pause menu) */
static bool g_hideUI = false;                /* the HIDE UI button: no text / menus on either screen */
static bool g_quit = false;                  /* the pause menu asked to leave the whole game */
static bool g_grabTog[2];                    /* grab toggles: [0] = left hand (B button), [1] = right hand (A button) */
static void grab_clear(void) { g_grabTog[0] = g_grabTog[1] = false; }
static int  g_pauseSel = 0;                  /* highlighted row of the pause menu */

/* ---------------------------------------------------------------------------
 *  ONLINE, part 1: the connection.
 *  A background thread opens a TLS connection to the Cloudflare server, upgrades it to a
 *  WebSocket and then just shuffles small binary messages in and out through two queues.
 *  The game never waits on the network: it only reads / writes those queues.
 * ------------------------------------------------------------------------- */
enum { NETS_OFF, NETS_CONNECTING, NETS_ONLINE, NETS_ERROR };
#define NT_IN_N     96        /* (voice packets share this queue) */
#define NT_OUT_N    24
#define NT_MSG_MAX  480        /* biggest message we accept from the server */
#define NT_OUT_MAX  80         /* biggest message we send                   */
#define NT_VOICE_MAX 300       /* biggest voice packet we send              */
#define NT_BALLS    14         /* footballs + sandbox props                  */
#define NT_VQ_N     6          /* voice packets waiting to be sent          */

typedef struct { int len; u8 d[NT_MSG_MAX]; } NetMsg;
typedef struct { int len; u8 d[NT_OUT_MAX]; } NetOutMsg;
typedef struct { int len; u8 d[NT_VOICE_MAX]; } NetVoiceMsg;

static struct {
	volatile int state;        /* NETS_*                                        */
	volatile int stop;         /* ask the thread to quit                        */
	volatile int gen;          /* connection number: a thread of an older number quits on its own */
	volatile int threads;      /* network threads that are still running (normally 0 or 1)         */
	volatile u32 lastRx;       /* when the server last sent us something (ms, wraps)               */
	volatile u32 startMs;      /* when this connection attempt began (ms, wraps)                   */
	char      host[96];
	char      code[8];         /* private room code */
	char      status[80];      /* what to show the player                       */
	LightLock lock;
	bool      lockInit;
	NetMsg    inq[NT_IN_N];  int inHead, inTail;
	NetOutMsg outq[NT_OUT_N]; int outHead, outTail;
	NetVoiceMsg vq[NT_VQ_N];  int vqHead, vqTail;      /* voice packets (oldest dropped when full) */
	u8        pose[NT_OUT_MAX]; int poseLen; bool poseFresh;   /* only the newest pose is ever sent */
	u8        ball[NT_BALLS][16]; int ballLen[NT_BALLS]; bool ballFresh[NT_BALLS];   /* footballs + props: only the newest state of each is sent */
	bool      socUp, sslUp, psUp;
	u32      *socBuf;
} g_nt;

static char g_ntDiag[5][72];       /* one line per way of connecting for the connect-error screen (what happened) */

static void nt_set(int state, const char *fmt, ...)
{
	va_list ap;
	LightLock_Lock(&g_nt.lock);
	va_start(ap, fmt);
	vsnprintf(g_nt.status, sizeof(g_nt.status), fmt, ap);
	va_end(ap);
	g_nt.state = state;
	LightLock_Unlock(&g_nt.lock);
}

static int nt_get_status(char *dst, size_t n)
{
	int s;
	if (!g_nt.lockInit) { snprintf(dst, n, "%s", ""); return NETS_OFF; }
	LightLock_Lock(&g_nt.lock);
	snprintf(dst, n, "%s", g_nt.status);
	s = g_nt.state;
	LightLock_Unlock(&g_nt.lock);
	return s;
}

static void nt_push_in(const u8 *d, int len)             /* network thread -> game */
{
	if (len <= 0 || len > NT_MSG_MAX) return;
	LightLock_Lock(&g_nt.lock);
	int next = (g_nt.inHead + 1) % NT_IN_N;
	if (next != g_nt.inTail) {
		NetMsg *m = &g_nt.inq[g_nt.inHead];
		m->len = len;
		memcpy(m->d, d, (size_t)len);
		g_nt.inHead = next;
	}
	LightLock_Unlock(&g_nt.lock);
}

static bool nt_pop(NetMsg *out)                           /* game: next message from the server */
{
	bool got = false;
	if (!g_nt.lockInit) return false;
	LightLock_Lock(&g_nt.lock);
	if (g_nt.inTail != g_nt.inHead) {
		*out = g_nt.inq[g_nt.inTail];
		g_nt.inTail = (g_nt.inTail + 1) % NT_IN_N;
		got = true;
	}
	LightLock_Unlock(&g_nt.lock);
	return got;
}

static void nt_send_event(const u8 *d, int len)           /* game -> server, reliable one-shot */
{
	if (!g_nt.lockInit || g_nt.state != NETS_ONLINE || len <= 0 || len > NT_OUT_MAX) return;
	LightLock_Lock(&g_nt.lock);
	int next = (g_nt.outHead + 1) % NT_OUT_N;
	if (next != g_nt.outTail) {
		NetOutMsg *m = &g_nt.outq[g_nt.outHead];
		m->len = len;
		memcpy(m->d, d, (size_t)len);
		g_nt.outHead = next;
	}
	LightLock_Unlock(&g_nt.lock);
}

static void nt_send_pose(const u8 *d, int len)            /* game -> server, newest wins */
{
	if (!g_nt.lockInit || g_nt.state != NETS_ONLINE || len <= 0 || len > NT_OUT_MAX) return;
	LightLock_Lock(&g_nt.lock);
	memcpy(g_nt.pose, d, (size_t)len);
	g_nt.poseLen = len;
	g_nt.poseFresh = true;
	LightLock_Unlock(&g_nt.lock);
}

static void nt_send_voice(const u8 *d, int len)           /* game -> server, voice packet */
{
	if (!g_nt.lockInit || g_nt.state != NETS_ONLINE || len <= 0 || len > NT_VOICE_MAX) return;
	LightLock_Lock(&g_nt.lock);
	int next = (g_nt.vqHead + 1) % NT_VQ_N;
	if (next == g_nt.vqTail) g_nt.vqTail = (g_nt.vqTail + 1) % NT_VQ_N;      /* full: the oldest one is dropped */
	NetVoiceMsg *m = &g_nt.vq[g_nt.vqHead];
	m->len = len;
	memcpy(m->d, d, (size_t)len);
	g_nt.vqHead = next;
	LightLock_Unlock(&g_nt.lock);
}

static void nt_send_ball(int i, const u8 *d, int len)     /* game -> server, football state, newest wins */
{
	if (i < 0 || i >= NT_BALLS || !g_nt.lockInit || g_nt.state != NETS_ONLINE || len <= 0 || len > 16) return;
	LightLock_Lock(&g_nt.lock);
	memcpy(g_nt.ball[i], d, (size_t)len);
	g_nt.ballLen[i] = len;
	g_nt.ballFresh[i] = true;
	LightLock_Unlock(&g_nt.lock);
}

static u32 nt_rand(void)
{
	static u32 s = 0;
	if (!s) s = (u32)svcGetSystemTick() | 1u;
	s = s * 1664525u + 1013904223u;
	return s ^ (u32)svcGetSystemTick();
}


/* WebSocket frame (client frames must be masked) */
static int ws_make_frame(u8 *out, const u8 *pl, int n, int op)
{
	int o = 0;
	out[o++] = (u8)(0x80 | op);
	if (n < 126) out[o++] = (u8)(0x80 | n);
	else { out[o++] = (u8)(0x80 | 126); out[o++] = (u8)(n >> 8); out[o++] = (u8)n; }
	u32 r = nt_rand();
	u8 mk[4] = { (u8)r, (u8)(r >> 8), (u8)(r >> 16), (u8)(r >> 24) };
	memcpy(out + o, mk, 4);
	o += 4;
	for (int i = 0; i < n; i++) out[o + i] = (u8)(pl[i] ^ mk[i & 3]);
	return o + n;
}

/* Look at the start of the receive buffer.  1 = a whole frame is there (header length *hl, payload length *pl),
 * 0 = wait for more bytes, -1 = not something we understand. */
static int ws_peek_frame(const u8 *rx, int rxn, int cap, int *op, int *hl, int *pl)
{
	if (rxn < 2) return 0;
	*op = rx[0] & 0x0F;
	int ml = rx[1] & 0x7F;
	if (rx[1] & 0x80) return -1;                 /* servers never mask */
	*hl = 2;
	if (ml == 126) { if (rxn < 4) return 0; *pl = (rx[2] << 8) | rx[3]; *hl = 4; }
	else if (ml == 127) return -1;
	else *pl = ml;
	if (*hl + *pl > cap) return -1;
	return (rxn >= *hl + *pl) ? 1 : 0;
}



/* ---------------------------------------------------------------------------
 *  What each way of connecting did the last time it was tried (shown on the NETWORK INFO screen).
 *  One slot per way (not per try), written by the network thread, read by the game under the same lock.
 * ------------------------------------------------------------------------- */
enum { NM_TLS_GCM, NM_TLS_CBC, NM_TLS_OLD, NM_TLS_DEFAULT, NM_SYSTEM, NM_COUNT };
static const char *k_nmName[NM_COUNT] = { "TLS GCM", "TLS CBC", "TLS OLD", "TLS STD", "SYSTEM" };
static int g_ntBest = -1;                                /* the way that worked last time */
enum { NL_UNTRIED, NL_OK, NL_FAILED };
static struct { int st; char why[72]; } g_netLog[NM_COUNT];

static void nt_log_set(int method, int st, const char *why)
{
	if (method < 0 || method >= NM_COUNT || !g_nt.lockInit) return;
	LightLock_Lock(&g_nt.lock);
	g_netLog[method].st = st;
	snprintf(g_netLog[method].why, sizeof(g_netLog[method].why), "%.71s", why);
	LightLock_Unlock(&g_nt.lock);
}

static void nt_log_get(int method, int *st, char *why, size_t n)
{
	*st = NL_UNTRIED;
	why[0] = 0;
	if (method < 0 || method >= NM_COUNT || !g_nt.lockInit) return;
	LightLock_Lock(&g_nt.lock);
	*st = g_netLog[method].st;
	snprintf(why, n, "%s", g_netLog[method].why);
	LightLock_Unlock(&g_nt.lock);
}

#if defined(HAVE_MBEDTLS) || defined(HAVE_SSLC)
/* ---------------------------------------------------------------------------
 *  Several ways of making the secure link.  They are tried one after the other until one gets all the way
 *  to the game server: a failure just moves on to the next one, and the one that worked is tried first next time.
 *     TLS GCM / CBC / OLD / STD   : the game's own TLS (mbedtls library) with four different sets of options
 *     SYSTEM                      : the 3DS's own secure-connection service (does not exist in every emulator)
 * ------------------------------------------------------------------------- */
enum { NTR_CANCEL, NTR_ENDED, NTR_FAILED, NTR_FATAL };   /* cancelled / was online and lost it / failed to get online / failed and no other way can help */

/* Everything below runs in the network thread.  `gen` is the number of THIS connection: when the
 * game cancels (or starts again) the number changes, and a thread of an older number quits on its own
 * (it never waits for the server for more than a fraction of a second, so that is quick; the SYSTEM way
 * may wait longer, then it is simply ignored from then on). */
#define NT_LIVE()      (g_nt.gen == gen && !g_nt.stop)
#define NT_SET(...)    do { if (g_nt.gen == gen) nt_set(__VA_ARGS__); } while (0)
#define NT_STEP(msg)   NT_SET(NETS_CONNECTING, "(%d/%d %s) %s", step + 1, total, k_nmName[method], msg)
#define NT_FAIL(...)   do { snprintf(why, whyN, __VA_ARGS__); rc = wasOnline ? NTR_ENDED : NTR_FAILED; goto done; } while (0)
#define NT_FATAL(...)  do { snprintf(why, whyN, __VA_ARGS__); rc = NTR_FATAL; goto done; } while (0)

static void nt_wait(int fd, short events, int ms)
{
	struct pollfd p;
	p.fd = fd; p.events = events; p.revents = 0;
	poll(&p, 1, ms);
}

#ifdef HAVE_MBEDTLS
/* The 3DS has a hardware random generator behind its "ps" service.  It is looked up by its link name and marked
 * weak, so the build can not fail on it: without it we fall back to a time based mix (fine here: the link is not
 * certificate-checked and the game has no secrets). */
extern int nt_ps_random(void *out, size_t len) __asm__("PS_GenerateRandomBytes") __attribute__((weak));

static int nt_entropy(void *p, unsigned char *out, size_t len)
{
	(void)p;
	if (g_nt.psUp && nt_ps_random && R_SUCCEEDED(nt_ps_random(out, len))) return 0;
	for (size_t i = 0; i < len; i++) out[i] = (u8)(nt_rand() >> 13);
	return 0;
}

/* what the TLS library reads / writes through: the socket plus a few counters for the error screen */
typedef struct { int fd; u32 sent, got; int err; } NtIo;

static int nt_bio_send(void *ctx, const unsigned char *buf, size_t len)
{
	NtIo *io = (NtIo *)ctx;
	int r = (int)send(io->fd, buf, len, 0);
	if (r < 0) {
		io->err = errno;
		if (errno == EAGAIN || errno == EWOULDBLOCK) return MBEDTLS_ERR_SSL_WANT_WRITE;
		return -0x004E;                                   /* MBEDTLS_ERR_NET_SEND_FAILED */
	}
	io->sent += (u32)r;
	return r;
}

static int nt_bio_recv(void *ctx, unsigned char *buf, size_t len)
{
	NtIo *io = (NtIo *)ctx;
	struct pollfd p;
	p.fd = io->fd; p.events = POLLIN; p.revents = 0;
	int pr = poll(&p, 1, 0);                              /* only read when something is really there, so recv never blocks */
	if (pr == 0) return MBEDTLS_ERR_SSL_WANT_READ;
	if (pr < 0) { io->err = errno; return -0x004C; }
	int r = (int)recv(io->fd, buf, len, 0);
	if (r < 0) {
		io->err = errno;
		if (errno == EAGAIN || errno == EWOULDBLOCK) return MBEDTLS_ERR_SSL_WANT_READ;
		return -0x004C;                                   /* MBEDTLS_ERR_NET_RECV_FAILED */
	}
	if (r == 0) return -0x0050;                           /* the other side closed the connection (MBEDTLS_ERR_NET_CONN_RESET) */
	io->got += (u32)r;
	return r;
}

/* write everything (the library may need several tries) */
static int nt_write_all(mbedtls_ssl_context *ssl, int fd, const u8 *buf, int len, int gen)
{
	int off = 0;
	u64 t0 = osGetTime();
	while (off < len) {
		int r = mbedtls_ssl_write(ssl, buf + off, (size_t)(len - off));
		if (r > 0) { off += r; continue; }
		if (r == MBEDTLS_ERR_SSL_WANT_WRITE) nt_wait(fd, POLLOUT, 20);
		else if (r == MBEDTLS_ERR_SSL_WANT_READ) nt_wait(fd, POLLIN, 20);
		else return r ? r : -1;
		if (!NT_LIVE() || osGetTime() - t0 > 8000) return -2;
	}
	return 0;
}
#endif /* HAVE_MBEDTLS */

#ifdef HAVE_SSLC
static int g_ntDbgW = -999;                    /* what the first sslcWrite really returned (for the error screen) */
static int g_ntDbgR = -999;                    /* what the first sslcRead really returned                         */

/* send everything through the 3DS's own secure link.  0 = ok */
static int nt_ssl_write_all(sslcContext *c, const u8 *buf, int len)
{
	for (int guard = 0; len > 0 && guard < 64; guard++) {
		int w = (int)sslcWrite(c, buf, (size_t)len);
		if (guard == 0) g_ntDbgW = w;
		if (w < 0) return w;
		if (w == 0 || w >= len) return 0;          /* (0 = all sent, for versions that do not report a count) */
		buf += w;
		len -= w;
	}
	return len > 0 ? -2 : 0;
}

/* Read from the 3DS's own secure link into a clean, page-aligned buffer in linear memory that the CPU has not
 * touched (the service writes into it behind the CPU's back), then copy the bytes out.
 * nz != NULL (first read only): the buffer is filled with a marker first, so the error screen can tell
 * "nothing was written" apart from "zeros were written". */
#define NT_LB 2048
static int nt_ssl_read(sslcContext *c, u8 *lb, u8 *dst, int cap, int *nz)
{
	if (cap > NT_LB) cap = NT_LB;
	if (nz) {
		memset(lb, 0xA5, NT_LB);
		GSPGPU_FlushDataCache(lb, NT_LB);
	}
	GSPGPU_InvalidateDataCache(lb, NT_LB);
	int n = (int)sslcRead(c, lb, (size_t)cap, false);
	if (nz) g_ntDbgR = n;
	GSPGPU_InvalidateDataCache(lb, NT_LB);
	if (n > cap) n = cap;
	if (n > 0) {
		memcpy(dst, lb, (size_t)n);
		if (nz) { int k = 0; for (int i = 0; i < n; i++) if (lb[i] != 0xA5) k++; *nz = k; }
	}
	return n;
}
#endif /* HAVE_SSLC */

/* one connection attempt = everything the network thread needs for one way of connecting */
typedef struct {
	int  method, fd, gen;
#ifdef HAVE_MBEDTLS
	mbedtls_ssl_context      ssl;
	mbedtls_ssl_config       conf;
	mbedtls_ctr_drbg_context drbg;
	NtIo                     io;
#endif
#ifdef HAVE_SSLC
	sslcContext sc;
	bool        haveSc;
	u8         *lbuf;
	int         hsInt;
	u32         hsOut;
#endif
} NtConn;

/* send bytes through the secure link: 0 = ok, < 0 = error */
static int nt_c_write(NtConn *c, const u8 *buf, int len)
{
#ifdef HAVE_SSLC
	if (c->method == NM_SYSTEM) return nt_ssl_write_all(&c->sc, buf, len);
#endif
#ifdef HAVE_MBEDTLS
	if (c->method != NM_SYSTEM) return nt_write_all(&c->ssl, c->fd, buf, len, c->gen);
#endif
	(void)buf; (void)len;
	return -1;
}

/* read from the secure link: > 0 = bytes, 0 = nothing there yet, < 0 = error.  (The SYSTEM way waits for data.) */
static int nt_c_read(NtConn *c, u8 *dst, int cap, int *nz)
{
#ifdef HAVE_SSLC
	if (c->method == NM_SYSTEM) {
		int n = nt_ssl_read(&c->sc, c->lbuf, dst, cap, nz);
		return n > 0 ? n : (n < 0 ? n : -1);
	}
#endif
#ifdef HAVE_MBEDTLS
	if (c->method != NM_SYSTEM) {
		int r = mbedtls_ssl_read(&c->ssl, dst, (size_t)cap);
		(void)nz;
		if (r > 0) return r;
		if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) return 0;
		return r ? r : -1;
	}
#endif
	(void)dst; (void)cap; (void)nz;
	return -1;
}

static void nt_errtxt(char *out, size_t n, int method, int ret)
{
	if (method == NM_SYSTEM) snprintf(out, n, "0X%08X", (unsigned)ret);
	else                     snprintf(out, n, "-0X%04X", (unsigned)(ret < 0 ? -ret : ret));
}

/* One try at joining the game with one way of connecting.  Returns NTR_*; `why` says what went wrong. */
static int nt_attempt(int gen, int method, int step, int total, char *why, size_t whyN)
{
	int rc = NTR_CANCEL;
	int fd = -1, ret = 0, rxn = 0;
	struct addrinfo hints, *res = NULL;
	u8 rx[2048];
	u8 txb[340];
	char req[320];
	char host[96];
	char et[24];
	bool wasOnline = false;
	const bool blocking = (method == NM_SYSTEM);
	u64 t0;
	NtConn c;

	memset(&c, 0, sizeof(c));
	c.method = method;
	c.fd = -1;
	c.gen = gen;
#ifdef HAVE_MBEDTLS
	c.io.fd = -1;
	mbedtls_ssl_init(&c.ssl);
	mbedtls_ssl_config_init(&c.conf);
	mbedtls_ctr_drbg_init(&c.drbg);
#endif
	why[0] = 0;
	snprintf(host, sizeof(host), "%s", g_nt.host);

	/* 1) find the server */
	NT_STEP("FINDING SERVER...");
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	ret = getaddrinfo(host, "443", &hints, &res);
	if (ret != 0 || !res) NT_FATAL("SERVER NAME NOT FOUND (%d) - CHECK WI-FI AND THE NAME", ret);
	if (!NT_LIVE()) goto done;

	/* 2) connect */
	NT_STEP("CONNECTING...");
	fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
	if (fd < 0) NT_FATAL("COULD NOT OPEN A SOCKET (%d)", errno);
	if (connect(fd, res->ai_addr, res->ai_addrlen) < 0) NT_FATAL("COULD NOT REACH THE SERVER (%d)", errno);
	freeaddrinfo(res);
	res = NULL;
	c.fd = fd;
#ifdef HAVE_MBEDTLS
	c.io.fd = fd;                                          /* the socket stays in normal (blocking) mode: reads wait for poll() first */
#endif
	if (!NT_LIVE()) goto done;

	/* 3) secure link.  The certificate is not checked: the server has no secrets and a 3DS has no
	 *    up-to-date list of trusted companies. */
	NT_STEP("SECURE HANDSHAKE...");
	if (method == NM_SYSTEM) {
#ifdef HAVE_SSLC
		c.lbuf = (u8 *)linearAlloc(NT_LB);
		if (!c.lbuf) NT_FATAL("OUT OF MEMORY");
		ret = (int)sslcCreateContext(&c.sc, fd, SSLCOPT_DisableVerify, host);
		if (R_FAILED(ret)) NT_FAIL("SECURE LINK SETUP FAILED (%08X)", (unsigned)ret);
		c.haveSc = true;
		ret = (int)sslcStartConnection(&c.sc, (void *)&c.hsInt, (void *)&c.hsOut);
		if (R_FAILED(ret)) NT_FAIL("SECURE HANDSHAKE FAILED (%08X)", (unsigned)ret);
#endif
	} else {
#ifdef HAVE_MBEDTLS
#if MBEDTLS_VERSION_MAJOR >= 3 && defined(MBEDTLS_PSA_CRYPTO_C)
		psa_crypto_init();
#endif
		ret = mbedtls_ctr_drbg_seed(&c.drbg, nt_entropy, NULL, (const unsigned char *)"gt3ds", 5);
		if (ret) NT_FAIL("TLS: RANDOM SETUP FAILED (-0X%04X)", (unsigned)-ret);
		ret = mbedtls_ssl_config_defaults(&c.conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
		if (ret) NT_FAIL("TLS: CONFIG FAILED (-0X%04X)", (unsigned)-ret);
		mbedtls_ssl_conf_authmode(&c.conf, MBEDTLS_SSL_VERIFY_NONE);
		mbedtls_ssl_conf_rng(&c.conf, mbedtls_ctr_drbg_random, &c.drbg);
		{
			static const int suitesGcm[] = { MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256, 0 };
			static const int suitesCbc[] = { MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA, 0 };
			static const mbedtls_ecp_group_id curves[] = { MBEDTLS_ECP_DP_SECP256R1, MBEDTLS_ECP_DP_NONE };
			if (method == NM_TLS_GCM) {                        /* plain: P-256 curve + AES-GCM */
				mbedtls_ssl_conf_ciphersuites(&c.conf, suitesGcm);
				mbedtls_ssl_conf_curves(&c.conf, curves);
			} else if (method == NM_TLS_CBC || method == NM_TLS_OLD) {   /* older style: P-256 curve + AES-CBC */
				mbedtls_ssl_conf_ciphersuites(&c.conf, suitesCbc);
				mbedtls_ssl_conf_curves(&c.conf, curves);
			}                                                  /* NM_TLS_DEFAULT: the library's own choice */
			if (method == NM_TLS_OLD) {                        /* ... and without the newer TLS extras, like an old browser */
#if defined(MBEDTLS_SSL_EXTENDED_MASTER_SECRET)
				mbedtls_ssl_conf_extended_master_secret(&c.conf, MBEDTLS_SSL_EXTENDED_MS_DISABLED);
#endif
#if defined(MBEDTLS_SSL_ENCRYPT_THEN_MAC)
				mbedtls_ssl_conf_encrypt_then_mac(&c.conf, MBEDTLS_SSL_ETM_DISABLED);
#endif
			}
		}
#if MBEDTLS_VERSION_MAJOR > 3 || (MBEDTLS_VERSION_MAJOR == 3 && MBEDTLS_VERSION_MINOR >= 2)
		mbedtls_ssl_conf_max_tls_version(&c.conf, MBEDTLS_SSL_VERSION_TLS1_2);
#endif
		ret = mbedtls_ssl_setup(&c.ssl, &c.conf);
		if (ret) NT_FAIL("TLS: SETUP FAILED (-0X%04X)", (unsigned)-ret);
		mbedtls_ssl_set_hostname(&c.ssl, host);            /* SNI: Cloudflare needs the name */
		mbedtls_ssl_set_bio(&c.ssl, &c.io, nt_bio_send, nt_bio_recv, NULL);
		t0 = osGetTime();
		for (;;) {
			ret = mbedtls_ssl_handshake(&c.ssl);
			if (ret == 0) break;
			if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
				NT_FAIL("TLS HANDSHAKE FAILED (-0X%04X) ST%d S%u R%u", (unsigned)-ret,   /* ST = how far it got, S / R = bytes sent / received */
				        (int)c.ssl.state, (unsigned)c.io.sent, (unsigned)c.io.got);
			if (!NT_LIVE()) goto done;
			if (osGetTime() - t0 > 12000) NT_FAIL("TLS HANDSHAKE TIMED OUT");
			nt_wait(fd, ret == MBEDTLS_ERR_SSL_WANT_WRITE ? POLLOUT : POLLIN, 50);
		}
#endif
	}
	if (!NT_LIVE()) goto done;

	/* 4) WebSocket upgrade */
	NT_STEP("JOINING GAME...");
	ret = snprintf(req, sizeof(req),
	               "GET /ws%s%s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
	               "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\nUser-Agent: gt3ds\r\n\r\n",
	               g_nt.code[0] ? "?code=" : "", g_nt.code, host);
	ret = nt_c_write(&c, (const u8 *)req, ret);
	if (ret < 0) { nt_errtxt(et, sizeof(et), method, ret); NT_FAIL("COULD NOT SEND TO THE SERVER (%s)", et); }
	{
		int hend = -1, nz = 0;
		bool firstRead = true;
#ifdef HAVE_SSLC
		const int wr0 = g_ntDbgW;
#endif
		memset(rx, 0, sizeof(rx));
		t0 = osGetTime();
		while (hend < 0) {
			if (!NT_LIVE()) goto done;
			if (osGetTime() - t0 > 12000) NT_FAIL("SERVER DID NOT ANSWER");
			if (rxn >= (int)sizeof(rx) - 1) {
				/* DIAGNOSTIC: show what really came back = how many bytes, the first 8 as hex, then the first 16 as text */
				char hx[40], tx[20];
				int hl = 0;
				for (int i = 0; i < 8; i++) hl += snprintf(hx + hl, sizeof(hx) - (size_t)hl, "%02X ", (unsigned)rx[i]);
				for (int i = 0; i < 16; i++) tx[i] = (rx[i] >= 32 && rx[i] < 127) ? (char)rx[i] : '.';
				tx[16] = 0;
				NT_FAIL("BAD REPLY %dB %s%s", rxn, hx, tx);
			}
			ret = nt_c_read(&c, rx + rxn, (int)sizeof(rx) - 1 - rxn, firstRead ? &nz : NULL);
			if (ret > 0) {
				rxn += ret;
				rx[rxn] = 0;
#ifdef HAVE_SSLC
				if (firstRead && method == NM_SYSTEM && rxn >= 5 && memcmp(rx, "HTTP/", 5) != 0)
					/* R = what the read returned, N = how many bytes the 3DS really wrote into the buffer,
					 * W = what the write returned, H = what the handshake reported inside, B = first 4 bytes */
					NT_FAIL("BAD START R%d N%d W%d H%d B%02X%02X%02X%02X", g_ntDbgR, nz, wr0, c.hsInt,
					        (unsigned)rx[0], (unsigned)rx[1], (unsigned)rx[2], (unsigned)rx[3]);
#endif
				firstRead = false;
				/* look for the end of the headers byte by byte (strstr would stop at a stray zero byte) */
				for (int i = 0; i + 3 < rxn; i++)
					if (rx[i] == '\r' && rx[i + 1] == '\n' && rx[i + 2] == '\r' && rx[i + 3] == '\n') { hend = i + 4; break; }
			} else if (ret == 0) {
				nt_wait(fd, POLLIN, 50);
			} else {
				nt_errtxt(et, sizeof(et), method, ret);
				NT_FAIL("NO ANSWER FROM SERVER (%s)", et);
			}
		}
		if (strncmp((char *)rx, "HTTP/1.1 101", 12) != 0)
			NT_FATAL("SERVER SAID %d - CHECK THE SERVER NAME", atoi((char *)rx + 9));
		memmove(rx, rx + hend, (size_t)(rxn - hend));
		rxn -= hend;
	}

	/* 5) connected.  The server sends a snapshot ~15 times a second.  Every round of this loop we send the
	 *    newest pose (plus any rip / throw), then take what has arrived and cut it into messages for the game.
	 *    (One thread does all the secure-link calls, so reading and writing never get in each other's way.) */
	NT_SET(NETS_ONLINE, "CONNECTED");
	wasOnline = true;
	u64 lastTx = osGetTime();
	g_nt.lastRx = (u32)osGetTime();
	if (g_nt.gen == gen) { g_ntBest = method; nt_log_set(method, NL_OK, "CONNECTED"); }
	for (;;) {
		if (!NT_LIVE()) break;

		/* send: one-shot events first, then the newest pose, then voice */
		for (int guard = 0; guard < 8; guard++) {
			u8 msg[NT_VOICE_MAX];
			int n = 0;
			LightLock_Lock(&g_nt.lock);
			int bi = -1;
			for (int k = 0; k < NT_BALLS; k++) if (g_nt.ballFresh[k]) { bi = k; break; }
			if (g_nt.outHead != g_nt.outTail) {
				NetOutMsg *m = &g_nt.outq[g_nt.outTail];
				n = m->len;
				memcpy(msg, m->d, (size_t)n);
				g_nt.outTail = (g_nt.outTail + 1) % NT_OUT_N;
			} else if (g_nt.poseFresh) {
				n = g_nt.poseLen;
				memcpy(msg, g_nt.pose, (size_t)n);
				g_nt.poseFresh = false;
			} else if (bi >= 0) {
				n = g_nt.ballLen[bi];
				memcpy(msg, g_nt.ball[bi], (size_t)n);
				g_nt.ballFresh[bi] = false;
			} else if (g_nt.vqHead != g_nt.vqTail) {
				NetVoiceMsg *m = &g_nt.vq[g_nt.vqTail];
				n = m->len;
				memcpy(msg, m->d, (size_t)n);
				g_nt.vqTail = (g_nt.vqTail + 1) % NT_VQ_N;
			}
			LightLock_Unlock(&g_nt.lock);
			if (n <= 0) break;
			int fl = ws_make_frame(txb, msg, n, 2);
			if (nt_c_write(&c, txb, fl) < 0) NT_FAIL("CONNECTION LOST (SENDING)");
			lastTx = osGetTime();
		}
		if (osGetTime() - lastTx > 2000) {                      /* nothing sent for a while (the keyboard is open?): say hello so the server keeps us */
			static const u8 ka[3] = { 'p', 0xFF, 0xFF };
			int fl = ws_make_frame(txb, ka, 3, 2);
			if (nt_c_write(&c, txb, fl) < 0) NT_FAIL("CONNECTION LOST (SENDING)");
			lastTx = osGetTime();
		}

		/* receive: take what has arrived, then cut it into WebSocket frames */
		for (;;) {
			if (rxn >= (int)sizeof(rx)) NT_FAIL("SERVER SENT TOO MUCH");
			ret = nt_c_read(&c, rx + rxn, (int)sizeof(rx) - rxn, NULL);
			if (ret > 0) { rxn += ret; g_nt.lastRx = (u32)osGetTime(); }
			else if (ret == 0) break;
			else { nt_errtxt(et, sizeof(et), method, ret); NT_FAIL("CONNECTION LOST (%s)", et); }

			for (;;) {
				int op = 0, hl = 0, pl = 0;
				int fr = ws_peek_frame(rx, rxn, (int)sizeof(rx), &op, &hl, &pl);
				if (fr < 0) NT_FAIL("BAD FRAME FROM SERVER");
				if (fr == 0) break;
				if (op == 2 || op == 1) {
					if (g_nt.gen == gen) nt_push_in(rx + hl, pl);
				} else if (op == 8) {
					NT_FAIL("SERVER CLOSED THE CONNECTION");
				} else if (op == 9) {                           /* ping -> pong */
					int n = pl > 120 ? 120 : pl;
					int fl = ws_make_frame(txb, rx + hl, n, 10);
					if (nt_c_write(&c, txb, fl) < 0) NT_FAIL("CONNECTION LOST (SENDING)");
				}
				memmove(rx, rx + hl + pl, (size_t)(rxn - hl - pl));
				rxn -= hl + pl;
			}
			if (blocking) break;                                /* SYSTEM way: one read per round (it waits for data) */
		}
		if (!blocking) nt_wait(fd, POLLIN, 5);
	}

done:
	if (!NT_LIVE()) rc = NTR_CANCEL;                           /* the game cancelled: not a failure */
	if (wasOnline && fd >= 0 && !NT_LIVE()) {                  /* polite goodbye when the player leaves (best effort) */
		static const u8 bye[2] = { 0x03, 0xE8 };
		int fl = ws_make_frame(txb, bye, 2, 8);
		nt_c_write(&c, txb, fl);
	}
#ifdef HAVE_SSLC
	if (c.haveSc) sslcDestroyContext(&c.sc);
	if (c.lbuf) linearFree(c.lbuf);
#endif
#ifdef HAVE_MBEDTLS
	mbedtls_ssl_free(&c.ssl);
	mbedtls_ssl_config_free(&c.conf);
	mbedtls_ctr_drbg_free(&c.drbg);
#endif
	if (res) freeaddrinfo(res);
	if (fd >= 0) close(fd);
	return rc;
}

static bool nt_method_ok(int m)
{
	if (m == NM_SYSTEM) {
#ifdef HAVE_SSLC
		return g_nt.sslUp;
#else
		return false;
#endif
	}
#ifdef HAVE_MBEDTLS
	return true;
#else
	return false;
#endif
}

/* the network thread: try the ways of connecting one after the other */
static void nt_thread(void *arg)
{
	const int gen = (int)(intptr_t)arg;
	static const int pref[NM_COUNT] = { NM_TLS_GCM, NM_TLS_CBC, NM_TLS_OLD, NM_TLS_DEFAULT, NM_SYSTEM };
	int order[NM_COUNT], n = 0;
	char why[80];

	if (g_ntBest >= 0 && nt_method_ok(g_ntBest)) order[n++] = g_ntBest;
	for (int i = 0; i < NM_COUNT; i++)
		if (nt_method_ok(pref[i]) && pref[i] != g_ntBest) order[n++] = pref[i];
	if (n == 0) { if (g_nt.gen == gen) nt_set(NETS_ERROR, "NO WAY OF CONNECTING IS AVAILABLE IN THIS BUILD"); }
	for (int i = 0; i < n; i++) {
		if (g_nt.gen == gen) g_nt.startMs = (u32)osGetTime();      /* every way gets its own time limit */
		int rc = nt_attempt(gen, order[i], i, n, why, sizeof(why));
		if (rc == NTR_CANCEL) break;
		if (g_nt.gen == gen) {                                   /* remember what this way did (NETWORK INFO screen) */
			if (rc == NTR_ENDED) { char t[72]; snprintf(t, sizeof(t), "WORKED, THEN: %.56s", why); nt_log_set(order[i], NL_OK, t); }
			else nt_log_set(order[i], NL_FAILED, why);
		}
		if (g_nt.gen == gen && i < 5) snprintf(g_ntDiag[i], sizeof(g_ntDiag[i]), "%d %s: %s", i + 1, k_nmName[order[i]], why);
		if (rc == NTR_ENDED || rc == NTR_FATAL || i == n - 1) {
			if (g_nt.gen == gen) {
				if (rc == NTR_ENDED || rc == NTR_FATAL || n == 1) nt_set(NETS_ERROR, "%s", why);
				else nt_set(NETS_ERROR, "NONE OF THE %d WAYS TO CONNECT WORKED", n);
			}
			break;
		}
	}
	if (g_nt.gen == gen) {
		if (g_nt.stop) g_nt.state = NETS_OFF;
		else if (g_nt.state != NETS_ERROR) nt_set(NETS_ERROR, "DISCONNECTED");
	}
	g_nt.threads--;
}
#endif /* HAVE_MBEDTLS || HAVE_SSLC */

static bool nt_start(const char *host, char *why, size_t whyN)
{
#if !defined(HAVE_MBEDTLS) && !defined(HAVE_SSLC)
	(void)host;
	snprintf(why, whyN, "THIS BUILD HAS NO ONLINE SUPPORT (SEE SETUP)");
	return false;
#else
	if (!g_nt.lockInit) { LightLock_Init(&g_nt.lock); g_nt.lockInit = true; }
	if (!g_nt.socUp) {
		g_nt.socBuf = (u32 *)memalign(0x1000, 0x30000);
		if (!g_nt.socBuf || R_FAILED(socInit(g_nt.socBuf, 0x30000))) {
			free(g_nt.socBuf);
			g_nt.socBuf = NULL;
			snprintf(why, whyN, "NETWORK SERVICE FAILED TO START");
			return false;
		}
		g_nt.socUp = true;
	}
	if (!g_nt.psUp && R_SUCCEEDED(psInit())) g_nt.psUp = true;       /* the 3DS's random number generator */
#ifdef HAVE_SSLC
	if (!g_nt.sslUp && R_SUCCEEDED(sslcInit(0))) g_nt.sslUp = true;  /* the 3DS's own secure-connection service (an emulator may not have it) */
#endif
	LightLock_Lock(&g_nt.lock);
	g_nt.gen++;                                   /* an older thread (if any) is ignored from now on and quits by itself */
	g_nt.inHead = g_nt.inTail = g_nt.outHead = g_nt.outTail = 0;
	g_nt.vqHead = g_nt.vqTail = 0;
	g_nt.poseFresh = false;
	memset(g_nt.ballFresh, 0, sizeof(g_nt.ballFresh));
	snprintf(g_nt.host, sizeof(g_nt.host), "%s", host);
	snprintf(g_nt.code, sizeof(g_nt.code), "%s", g_roomCode);
	snprintf(g_nt.status, sizeof(g_nt.status), "STARTING...");
	for (int i = 0; i < 5; i++) g_ntDiag[i][0] = 0;
	g_nt.state = NETS_CONNECTING;
	g_nt.stop = 0;
	g_nt.lastRx = (u32)osGetTime();
	g_nt.startMs = g_nt.lastRx;
	g_nt.threads++;
	int gen = g_nt.gen;
	LightLock_Unlock(&g_nt.lock);
	s32 prio = 0x30;
	svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
	prio = (prio > 0x19) ? prio - 1 : prio;
	Thread t = threadCreate(nt_thread, (void *)(intptr_t)gen, 192 * 1024, prio, -2, true);
	if (!t) {
		g_nt.threads--;
		g_nt.state = NETS_OFF;
		snprintf(why, whyN, "COULD NOT START THE NETWORK THREAD");
		return false;
	}
	return true;
#endif
}

static void nt_stop(void)
{
	g_nt.gen++;                                   /* the thread (it may be waiting for the server) lets go by itself */
	if (g_nt.state != NETS_ERROR) g_nt.state = NETS_OFF;
}

/* called every frame while playing online: has the server gone quiet? */
static void nt_watchdog(void)
{
	if (!g_nt.lockInit) return;
	u32 now = (u32)osGetTime();
	if (g_nt.state == NETS_ONLINE && now - g_nt.lastRx > 10000u) {
		g_nt.gen++;                               /* the stuck thread is ignored from now on */
		nt_set(NETS_ERROR, "SERVER STOPPED ANSWERING");
	} else if (g_nt.state == NETS_CONNECTING && now - g_nt.startMs > 25000u) {
		g_nt.gen++;
		nt_set(NETS_ERROR, "TIMED OUT - NO ANSWER FROM THE SERVER");
	}
}

static void nt_shutdown(void)                  /* at exit */
{
	g_nt.stop = 1;
	g_nt.gen++;
	for (int i = 0; i < 150 && g_nt.threads > 0; i++) svcSleepThread(10000000LL);   /* wait up to 1.5 s */
	if (g_nt.threads <= 0) {
		if (g_nt.socUp) { socExit(); free(g_nt.socBuf); g_nt.socUp = false; }
		if (g_nt.psUp) { psExit(); g_nt.psUp = false; }
#ifdef HAVE_SSLC
		if (g_nt.sslUp) { sslcExit(); g_nt.sslUp = false; }
#endif
	}
}


/* ---------------------------------------------------------------------------
 *  IN-GAME UPDATER.  Main menu > UPDATE GAME (or SELECT).  It downloads the .cia from your GitHub release
 *  (https://github.com/deustch1/gilla3ds/releases/download/release/gilla3ds.cia, fetched through your Cloudflare server)
 *  to the SD card and installs it with the 3DS's own installer.  That is all it does.
 *  (Installing needs the installer service: it works when the game is started from the Homebrew Launcher.)
 * ------------------------------------------------------------------------- */
enum { UP_IDLE, UP_DOWNLOADING, UP_DONE, UP_ERROR };
static struct {
	volatile int state;
	volatile int threads;
	volatile int got, total;
	char      msg[80];
	char      host[96];
	LightLock lock;
	bool      lockInit;
} g_up;
static bool g_upOpen = false;

static void up_say(int state, const char *fmt, ...)
{
	va_list ap;
	if (!g_up.lockInit) { LightLock_Init(&g_up.lock); g_up.lockInit = true; }
	LightLock_Lock(&g_up.lock);
	va_start(ap, fmt);
	vsnprintf(g_up.msg, sizeof(g_up.msg), fmt, ap);
	va_end(ap);
	g_up.state = state;
	LightLock_Unlock(&g_up.lock);
}

static void up_get_msg(char *dst, size_t n)
{
	if (!g_up.lockInit) { dst[0] = 0; return; }
	LightLock_Lock(&g_up.lock);
	snprintf(dst, n, "%s", g_up.msg);
	LightLock_Unlock(&g_up.lock);
}

#ifdef HAVE_MBEDTLS
typedef struct { int fd; mbedtls_ssl_context ssl; mbedtls_ssl_config conf; mbedtls_ctr_drbg_context drbg; NtIo io; } UpTls;

static void up_tls_close(UpTls *t)
{
	mbedtls_ssl_free(&t->ssl);
	mbedtls_ssl_config_free(&t->conf);
	mbedtls_ctr_drbg_free(&t->drbg);
	if (t->fd >= 0) close(t->fd);
	t->fd = -1;
}

/* open a secure link to the server with one of the four TLS ways (the same ones the game uses) */
static bool up_tls_open(UpTls *t, const char *host, int method, char *why, size_t whyN)
{
	struct addrinfo hints, *res = NULL;
	int ret;
	u64 t0;
	memset(t, 0, sizeof(*t));
	t->fd = -1;
	t->io.fd = -1;
	mbedtls_ssl_init(&t->ssl);
	mbedtls_ssl_config_init(&t->conf);
	mbedtls_ctr_drbg_init(&t->drbg);
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	ret = getaddrinfo(host, "443", &hints, &res);
	if (ret != 0 || !res) { snprintf(why, whyN, "SERVER NAME NOT FOUND (%d)", ret); goto fail; }
	t->fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
	if (t->fd < 0) { snprintf(why, whyN, "COULD NOT OPEN A SOCKET (%d)", errno); goto fail; }
	if (connect(t->fd, res->ai_addr, res->ai_addrlen) < 0) { snprintf(why, whyN, "COULD NOT REACH THE SERVER (%d)", errno); goto fail; }
	freeaddrinfo(res);
	res = NULL;
	t->io.fd = t->fd;
#if MBEDTLS_VERSION_MAJOR >= 3 && defined(MBEDTLS_PSA_CRYPTO_C)
	psa_crypto_init();
#endif
	ret = mbedtls_ctr_drbg_seed(&t->drbg, nt_entropy, NULL, (const unsigned char *)"gt3ds", 5);
	if (ret) { snprintf(why, whyN, "TLS: RANDOM SETUP FAILED (-0X%04X)", (unsigned)-ret); goto fail; }
	ret = mbedtls_ssl_config_defaults(&t->conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
	if (ret) { snprintf(why, whyN, "TLS: CONFIG FAILED (-0X%04X)", (unsigned)-ret); goto fail; }
	mbedtls_ssl_conf_authmode(&t->conf, MBEDTLS_SSL_VERIFY_NONE);
	mbedtls_ssl_conf_rng(&t->conf, mbedtls_ctr_drbg_random, &t->drbg);
	{
		static const int suitesGcm[] = { MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256, 0 };
		static const int suitesCbc[] = { MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA, MBEDTLS_TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA, 0 };
		static const mbedtls_ecp_group_id curves[] = { MBEDTLS_ECP_DP_SECP256R1, MBEDTLS_ECP_DP_NONE };
		if (method == NM_TLS_GCM) {
			mbedtls_ssl_conf_ciphersuites(&t->conf, suitesGcm);
			mbedtls_ssl_conf_curves(&t->conf, curves);
		} else if (method == NM_TLS_CBC || method == NM_TLS_OLD) {
			mbedtls_ssl_conf_ciphersuites(&t->conf, suitesCbc);
			mbedtls_ssl_conf_curves(&t->conf, curves);
		}
		if (method == NM_TLS_OLD) {
#if defined(MBEDTLS_SSL_EXTENDED_MASTER_SECRET)
			mbedtls_ssl_conf_extended_master_secret(&t->conf, MBEDTLS_SSL_EXTENDED_MS_DISABLED);
#endif
#if defined(MBEDTLS_SSL_ENCRYPT_THEN_MAC)
			mbedtls_ssl_conf_encrypt_then_mac(&t->conf, MBEDTLS_SSL_ETM_DISABLED);
#endif
		}
	}
#if MBEDTLS_VERSION_MAJOR > 3 || (MBEDTLS_VERSION_MAJOR == 3 && MBEDTLS_VERSION_MINOR >= 2)
	mbedtls_ssl_conf_max_tls_version(&t->conf, MBEDTLS_SSL_VERSION_TLS1_2);
#endif
	ret = mbedtls_ssl_setup(&t->ssl, &t->conf);
	if (ret) { snprintf(why, whyN, "TLS: SETUP FAILED (-0X%04X)", (unsigned)-ret); goto fail; }
	mbedtls_ssl_set_hostname(&t->ssl, host);
	mbedtls_ssl_set_bio(&t->ssl, &t->io, nt_bio_send, nt_bio_recv, NULL);
	t0 = osGetTime();
	for (;;) {
		ret = mbedtls_ssl_handshake(&t->ssl);
		if (ret == 0) break;
		if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
			snprintf(why, whyN, "TLS HANDSHAKE FAILED (-0X%04X)", (unsigned)-ret);
			goto fail;
		}
		if (osGetTime() - t0 > 12000) { snprintf(why, whyN, "TLS HANDSHAKE TIMED OUT"); goto fail; }
		nt_wait(t->fd, ret == MBEDTLS_ERR_SSL_WANT_WRITE ? POLLOUT : POLLIN, 50);
	}
	return true;
fail:
	if (res) freeaddrinfo(res);
	up_tls_close(t);
	return false;
}

static int up_write_all(UpTls *t, const u8 *buf, int len)
{
	int off = 0;
	u64 t0 = osGetTime();
	while (off < len) {
		int r = mbedtls_ssl_write(&t->ssl, buf + off, (size_t)(len - off));
		if (r > 0) { off += r; continue; }
		if (r == MBEDTLS_ERR_SSL_WANT_WRITE) nt_wait(t->fd, POLLOUT, 20);
		else if (r == MBEDTLS_ERR_SSL_WANT_READ) nt_wait(t->fd, POLLIN, 20);
		else return -1;
		if (osGetTime() - t0 > 10000) return -2;
	}
	return 0;
}

/* where the body of the answer goes: into a file, or into a small text buffer */
typedef struct {
	bool  chunked, hasLen, done, ext, gotDigit;
	long  remain, csize;
	int   cst;                         /* chunked: 0 size line, 1 data, 2 end of line after the data */
	FILE *out;
	char *small;
	int   smallCap, smallN;
} UpBody;

static int up_emit(UpBody *b, const u8 *d, int n)
{
	if (n <= 0) return 0;
	if (b->out) {
		if (fwrite(d, 1, (size_t)n, b->out) != (size_t)n) return -1;
		g_up.got += n;
	} else if (b->small) {
		int room = b->smallCap - 1 - b->smallN;
		int c = n < room ? n : room;
		if (c > 0) { memcpy(b->small + b->smallN, d, (size_t)c); b->smallN += c; b->small[b->smallN] = 0; }
	}
	return 0;
}

/* feed received bytes into the body (handles both "Content-Length" and "chunked" answers) */
static int up_feed(UpBody *b, const u8 *d, int n)
{
	int i = 0;
	while (i < n && !b->done) {
		if (!b->chunked) {
			long take = n - i;
			if (b->hasLen && take > b->remain) take = b->remain;
			if (up_emit(b, d + i, (int)take) < 0) return -1;
			i += (int)take;
			if (b->hasLen) { b->remain -= take; if (b->remain <= 0) b->done = true; }
		} else if (b->cst == 0) {                        /* the hex size of the next chunk */
			u8 c = d[i++];
			if (c == '\n') {
				if (b->gotDigit) {
					if (b->csize == 0) b->done = true;
					else { b->remain = b->csize; b->cst = 1; }
				}
				b->csize = 0; b->ext = false; b->gotDigit = false;
			} else if (c == ';') b->ext = true;
			else if (!b->ext && isxdigit(c)) {
				b->csize = b->csize * 16 + (c <= '9' ? c - '0' : (c | 32) - 'a' + 10);
				b->gotDigit = true;
			}
		} else if (b->cst == 1) {                        /* chunk data */
			long take = n - i;
			if (take > b->remain) take = b->remain;
			if (up_emit(b, d + i, (int)take) < 0) return -1;
			i += (int)take;
			b->remain -= take;
			if (b->remain <= 0) b->cst = 2;
		} else {                                         /* the end of line after the data */
			if (d[i++] == '\n') b->cst = 0;
		}
	}
	return 0;
}

/* GET https://host/path.  Body goes to `out` (a file) or `small` (text).  Returns 0 and the HTTP status in *status,
 * or < 0 with `why` filled in. */
static int up_fetch(const char *host, const char *path, FILE *out, char *small, int smallCap, int *status, char *why, size_t whyN)
{
	static const int pref[4] = { NM_TLS_GCM, NM_TLS_CBC, NM_TLS_OLD, NM_TLS_DEFAULT };
	int order[4], n = 0, rc = 0;
	UpTls t;
	bool opened = false, closed = false;
	u8 hb[2048], body[4096];
	char lh[2048], req[300];
	int hn = 0, hend = -1;
	UpBody b;
	u64 last;

	if (g_ntBest >= 0 && g_ntBest < 4) order[n++] = g_ntBest;
	for (int i = 0; i < 4; i++) if (pref[i] != g_ntBest) order[n++] = pref[i];
	why[0] = 0;
	for (int i = 0; i < n && !opened; i++) {
		char w[80];
		w[0] = 0;
		opened = up_tls_open(&t, host, order[i], w, sizeof(w));
		if (!opened) snprintf(why, whyN, "%s", w);
	}
	if (!opened) return -1;

	snprintf(req, sizeof(req), "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\nUser-Agent: gt3ds\r\n\r\n", path, host);
	if (up_write_all(&t, (const u8 *)req, (int)strlen(req)) < 0) { snprintf(why, whyN, "COULD NOT SEND TO THE SERVER"); rc = -2; goto done; }

	/* the answer's headers */
	last = osGetTime();
	while (hend < 0) {
		if (hn >= (int)sizeof(hb) - 1) { snprintf(why, whyN, "BAD ANSWER FROM THE SERVER"); rc = -3; goto done; }
		int r = mbedtls_ssl_read(&t.ssl, hb + hn, sizeof(hb) - 1 - (size_t)hn);
		if (r > 0) {
			hn += r;
			last = osGetTime();
			for (int i = 0; i + 3 < hn; i++)
				if (hb[i] == '\r' && hb[i + 1] == '\n' && hb[i + 2] == '\r' && hb[i + 3] == '\n') { hend = i + 4; break; }
		} else if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) {
			nt_wait(t.fd, POLLIN, 50);
		} else { snprintf(why, whyN, "SERVER HUNG UP EARLY"); rc = -4; goto done; }
		if (osGetTime() - last > 20000) { snprintf(why, whyN, "SERVER DID NOT ANSWER"); rc = -5; goto done; }
	}
	hb[hn] = 0;
	*status = (hn > 12 && memcmp(hb, "HTTP/1.", 7) == 0) ? atoi((const char *)hb + 9) : 0;
	if (*status != 200) goto done;

	memset(&b, 0, sizeof(b));
	b.out = out; b.small = small; b.smallCap = smallCap;
	if (small && smallCap > 0) small[0] = 0;
	{
		int hl = hend < (int)sizeof(lh) - 1 ? hend : (int)sizeof(lh) - 1;
		for (int i = 0; i < hl; i++) lh[i] = (char)tolower(hb[i]);
		lh[hl] = 0;
		const char *cl = strstr(lh, "content-length:");
		const char *te = strstr(lh, "transfer-encoding:");
		const char *tnl = te ? strchr(te, '\n') : NULL, *tch = te ? strstr(te, "chunked") : NULL;
		if (tch && (!tnl || tch < tnl)) b.chunked = true;
		else if (cl) { b.hasLen = true; b.remain = strtol(cl + 15, NULL, 10); g_up.total = (int)b.remain; if (b.remain <= 0) b.done = true; }
	}
	if (up_feed(&b, hb + hend, hn - hend) < 0) { snprintf(why, whyN, "SD CARD WRITE FAILED"); rc = -6; goto done; }
	last = osGetTime();
	while (!b.done) {
		int r = mbedtls_ssl_read(&t.ssl, body, sizeof(body));
		if (r > 0) {
			if (up_feed(&b, body, r) < 0) { snprintf(why, whyN, "SD CARD WRITE FAILED"); rc = -6; goto done; }
			last = osGetTime();
			continue;
		}
		if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) nt_wait(t.fd, POLLIN, 50);
		else { closed = true; break; }
		if (osGetTime() - last > 20000) { snprintf(why, whyN, "DOWNLOAD STOPPED"); rc = -7; goto done; }
	}
	if (!b.done && closed && (b.hasLen || b.chunked)) { snprintf(why, whyN, "DOWNLOAD WAS CUT OFF"); rc = -8; }
done:
	up_tls_close(&t);
	return rc;
}

/* hand a downloaded .cia to the 3DS installer */
static int up_install_cia(const char *path, char *why, size_t whyN)
{
	Result rc = amInit();
	if (R_FAILED(rc)) { snprintf(why, whyN, "NO PERMISSION TO INSTALL (%08X)", (unsigned)rc); return -1; }
	FILE *f = fopen(path, "rb");
	if (!f) { amExit(); snprintf(why, whyN, "CAN'T READ THE DOWNLOAD"); return -2; }
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	u8 *buf = (u8 *)malloc(65536);
	Handle cia = 0;
	int ret = 0;
	if (!buf) { fclose(f); amExit(); snprintf(why, whyN, "OUT OF MEMORY"); return -3; }
	rc = AM_StartCiaInstall(MEDIATYPE_SD, &cia);
	if (R_FAILED(rc)) { snprintf(why, whyN, "INSTALLER REFUSED (%08X)", (unsigned)rc); ret = -4; goto out; }
	g_up.got = 0;
	g_up.total = (int)size;
	{
		u64 off = 0;
		for (;;) {
			size_t r = fread(buf, 1, 65536, f);
			if (r == 0) break;
			u32 w = 0;
			rc = FSFILE_Write(cia, &w, off, buf, (u32)r, 0);
			if (R_FAILED(rc) || w != (u32)r) { snprintf(why, whyN, "INSTALL WRITE FAILED (%08X)", (unsigned)rc); AM_CancelCIAInstall(cia); ret = -5; goto out; }
			off += r;
			g_up.got = (int)off;
		}
	}
	rc = AM_FinishCiaInstall(cia);
	if (R_FAILED(rc)) { snprintf(why, whyN, "INSTALL FAILED (%08X)", (unsigned)rc); ret = -6; }
out:
	free(buf);
	fclose(f);
	amExit();
	return ret;
}

static void up_thread(void *arg)
{
	(void)arg;
	char why[80], host[96];
	int status = 0, rc;
	snprintf(host, sizeof(host), "%s", g_up.host);
	FILE *f = fopen(UPDATE_TMP_PATH, "wb");
	if (!f) {
		up_say(UP_ERROR, "CAN'T WRITE TO THE SD CARD");
	} else {
		rc = up_fetch(host, "/update/file", f, NULL, 0, &status, why, sizeof(why));
		fclose(f);
		if (rc < 0) { remove(UPDATE_TMP_PATH); up_say(UP_ERROR, "%s", why); }
		else if (status != 200) { remove(UPDATE_TMP_PATH); up_say(UP_ERROR, "SERVER SAID %d WHEN DOWNLOADING", status); }
		else {
			u8 magic[4] = { 0, 0, 0, 0 };
			long sz = 0;
			FILE *c = fopen(UPDATE_TMP_PATH, "rb");
			if (c) { if (fread(magic, 1, 4, c) != 4) sz = -1; fseek(c, 0, SEEK_END); if (sz == 0) sz = ftell(c); fclose(c); }
			if (sz < 50000 || magic[0] != 0x20 || magic[1] != 0x20 || magic[2] != 0 || magic[3] != 0) {
				remove(UPDATE_TMP_PATH);
				up_say(UP_ERROR, "THE DOWNLOAD WAS NOT A .CIA FILE");
			} else {
				up_say(UP_DOWNLOADING, "INSTALLING...");
				rc = up_install_cia(UPDATE_TMP_PATH, why, sizeof(why));
				remove(UPDATE_TMP_PATH);
				if (rc < 0) up_say(UP_ERROR, "%s", why);
				else up_say(UP_DONE, "INSTALLED! OPEN IT FROM THE HOME MENU");
			}
		}
	}
	g_up.threads--;
}
#endif /* HAVE_MBEDTLS */

static void up_begin(const char *host)
{
#ifndef HAVE_MBEDTLS
	(void)host;
	up_say(UP_ERROR, "THIS BUILD HAS NO TLS LIBRARY");
#else
	if (g_up.threads > 0) return;
	if (!host[0]) { up_say(UP_ERROR, "SET THE SERVER NAME FIRST"); return; }
	if (!g_nt.lockInit) { LightLock_Init(&g_nt.lock); g_nt.lockInit = true; }
	if (!g_nt.socUp) {
		g_nt.socBuf = (u32 *)memalign(0x1000, 0x30000);
		if (!g_nt.socBuf || R_FAILED(socInit(g_nt.socBuf, 0x30000))) {
			free(g_nt.socBuf);
			g_nt.socBuf = NULL;
			up_say(UP_ERROR, "NETWORK SERVICE FAILED TO START");
			return;
		}
		g_nt.socUp = true;
	}
	if (!g_nt.psUp && R_SUCCEEDED(psInit())) g_nt.psUp = true;
	snprintf(g_up.host, sizeof(g_up.host), "%s", host);
	g_up.got = 0;
	g_up.total = 0;
	up_say(UP_DOWNLOADING, "DOWNLOADING...");
	g_up.threads++;
	s32 prio = 0x30;
	svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
	prio = (prio > 0x19) ? prio - 1 : prio;
	Thread th = threadCreate(up_thread, NULL, 192 * 1024, prio, -2, true);
	if (!th) { g_up.threads--; up_say(UP_ERROR, "COULD NOT START THE UPDATER"); }
#endif
}

static void up_open(const char *host) { (void)host; g_upOpen = true; }

static void net_send_rip(int slot);            /* defined with the game sync code below */
static void net_send_throw(int slot, V3 v);
static void net_send_arm_rip(int slot, int mask);
static void net_send_smash(int slot);
static void net_send_hurt(int slot, float add);

/* ---------------------------------------------------------------------------
 *  Procedural textures (RGBA8, Morton-swizzled).  Sizes are 64x64 or smaller.
 * ------------------------------------------------------------------------- */
enum {
	T_CARPET, T_WALL, T_WALL2, T_CONC, T_CEIL, T_WHITE, T_SHADOW, T_FONT,
	T_FUR0,                      /* 6 fur skins   */
	T_FACE = T_FUR0 + 6,         /* painted face (transparent around it)   */
	T_FACE_M,                    /* the monster's face                     */
	T_WOOD, T_BRICK, T_COUCH, T_RUG,   /* the hangout */
	T_BLOOD,                     /* blood splat (red, irregular, see-through edge) */
	T_VOID, T_FACE_V,            /* the Gilla Pass monster: dark purple fur + glowing purple eyes */
	T_TILE, T_LOCKER, T_PAINT,   /* the school */
	NUM_TEX
};

static C3D_Tex g_tex[NUM_TEX];
static u32 g_lin[64 * 64];     /* linear texel scratch (row 0 = V 0)    */
static u32 g_swz[64 * 64];     /* swizzled (8x8 tiles, Morton) scratch  */
static u32 g_rng = 0x1234567u;

static u32 rnd(void) { g_rng = g_rng * 1664525u + 1013904223u; return g_rng >> 8; }
static int noise_i(int amp) { return (int)(rnd() % (u32)(2 * amp + 1)) - amp; }

/* GPU_RGBA8 texel = 0xRRGGBBAA */
static u32 rgba_a(int r, int g, int b, int a)
{
	r = clampi(r, 0, 255); g = clampi(g, 0, 255); b = clampi(b, 0, 255); a = clampi(a, 0, 255);
	return ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (u32)a;
}
static u32 rgba(int r, int g, int b) { return rgba_a(r, g, b, 255); }

static void gen_carpet(void)         /* damp yellow-brown carpet */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(9);
			int r = 146 + n, g = 124 + n, b = 62 + n / 2;
			if (((x / 16) + (y / 16)) & 1) { r -= 7; g -= 7; b -= 4; }
			if ((rnd() % 17u) == 0) { r -= 24; g -= 24; b -= 14; }
			g_lin[y * 64 + x] = rgba(r, g, b);
		}
}

static void gen_wallpaper(void)      /* yellow striped backrooms wallpaper */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int stripe = (x / 8) & 1;
			int r = stripe ? 216 : 204, g = stripe ? 194 : 183, b = stripe ? 94 : 84;
			int n = noise_i(5);
			if ((x % 8) == 0) { r -= 26; g -= 26; b -= 18; }
			if (((x * 7 + y * 13) % 97) < 2) { r -= 30; g -= 30; b -= 24; }   /* stains */
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_wallpaper2(void)     /* upstairs: older, greener paper with a dark band */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(5);
			int r = 186, g = 184, b = 112;
			if (((x + y) / 8) & 1) { r -= 10; g -= 10; b -= 8; }
			if (y >= 44) { r = 112; g = 98; b = 62; }
			if (y == 43) { r = 70; g = 62; b = 40; }
			if (((x * 5 + y * 11) % 89) < 2) { r -= 34; g -= 34; b -= 26; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_concrete(void)       /* stairs, slabs and blocks */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(8);
			int r = 152 + n, g = 150 + n, b = 142 + n;
			if ((x % 32) == 0 || (y % 32) == 0) { r -= 36; g -= 36; b -= 34; }
			if ((rnd() % 23u) == 0) { r -= 20; g -= 20; b -= 20; }
			g_lin[y * 64 + x] = rgba(r, g, b);
		}
}

static void gen_ceiling(void)        /* ceiling tiles, every other tile has a light panel */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int tx = x % 32, ty = y % 32, n = noise_i(3);
			int r = 226 + n, g = 224 + n, b = 208 + n;
			if (tx < 1 || ty < 1) { r = 150; g = 148; b = 136; }
			else if ((((x / 32) + (y / 32)) & 1) == 0 && tx >= 6 && tx < 26 && ty >= 8 && ty < 24) { r = 255; g = 255; b = 246; }
			g_lin[y * 64 + x] = rgba(r, g, b);
		}
}

static void gen_wood(void)           /* hangout: wooden planks */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int plank = y / 16, n = noise_i(5);
			int r = 158 + (plank & 1) * 12, g = 108 + (plank & 1) * 8, b = 64 + (plank & 1) * 4;
			if ((y % 16) == 0) { r -= 52; g -= 40; b -= 26; }
			else if (((x * 3 + plank * 19) % 29) < 2) { r -= 18; g -= 15; b -= 10; }
			if (x == ((plank * 23) % 64)) { r -= 40; g -= 32; b -= 22; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_brick(void)          /* hangout: red brick walls */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int row = y / 8, off = (row & 1) * 8;
			int xx = (x + off) % 64, bx = xx % 16, id = (xx / 16 + row * 5) & 3;
			int n = noise_i(6), r, g, b;
			if ((y % 8) == 0 || bx == 0) { r = 196; g = 188; b = 172; }
			else { r = 150 + id * 8; g = 70 + id * 4; b = 52 + id * 3; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_couch(void)          /* hangout: red fabric */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(5), r = 150, g = 34, b = 44;
			if (((x / 2) + (y / 2)) & 1) { r -= 10; g -= 4; b -= 4; }
			if ((x % 32) == 0 || (y % 32) == 0) { r -= 46; g -= 14; b -= 16; }
			g_lin[y * 64 + x] = rgba(r + n, g + n / 2, b + n / 2);
		}
}

static void gen_rug(void)            /* hangout: blue and cream square rings */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int dx = abs(x - 32), dy = abs(y - 32), d = dx > dy ? dx : dy;
			int n = noise_i(4), r = 70, g = 84, b = 150;
			if ((d / 8) & 1) { r = 196; g = 176; b = 120; }
			if (d >= 28) { r = 40; g = 46; b = 96; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_blood(void)          /* 32x32: dark red irregular splat with a few satellite drops */
{
	for (int y = 0; y < 32; y++)
		for (int x = 0; x < 32; x++) {
			float dx = ((float)x + 0.5f - 16.0f) / 16.0f, dy = ((float)y + 0.5f - 16.0f) / 16.0f;
			float d = sqrtf(dx * dx + dy * dy), an = atan2f(dy, dx);
			float edge = 0.58f + 0.17f * sinf(3.0f * an + 1.3f) + 0.10f * sinf(5.0f * an + 0.4f) + 0.07f * sinf(9.0f * an + 2.1f);
			float a = clampf((edge - d) / 0.14f, 0.0f, 1.0f);
			for (int k = 0; k < 4; k++) {
				float sa = 1.1f + 1.7f * (float)k, sx = cosf(sa) * 0.80f, sy = sinf(sa) * 0.80f;
				float sd = sqrtf((dx - sx) * (dx - sx) + (dy - sy) * (dy - sy));
				float sr = 0.07f + 0.02f * (float)(k & 1);
				a = fmaxf(a, clampf((sr - sd) / 0.04f, 0.0f, 1.0f));
			}
			int n = noise_i(6);
			g_lin[y * 32 + x] = rgba_a(120 - (int)(d * 45.0f) + n, 4 + (n > 0 ? n / 2 : 0), 6, (int)(a * 235.0f));
		}
}

static void gen_white(void)          /* 8x8 plain white (used for tint overlays) */
{
	for (int i = 0; i < 64; i++) g_lin[i] = rgba(255, 255, 255);
}

static void gen_shadow(void)         /* 32x32: soft black blob, alpha falls off */
{
	for (int y = 0; y < 32; y++)
		for (int x = 0; x < 32; x++) {
			float dx = ((float)x + 0.5f - 16.0f) / 16.0f, dy = ((float)y + 0.5f - 16.0f) / 16.0f;
			float d = sqrtf(dx * dx + dy * dy);
			float a = clampf(1.0f - d, 0.0f, 1.0f);
			a = a * (2.0f - a);
			g_lin[y * 32 + x] = rgba_a(0, 0, 0, (int)(a * 200.0f));
		}
}

static const char *k_furNames[6] = { "MONKE BROWN", "LAVA ORANGE", "ICE BLUE", "GOLD", "NEON GREEN", "GHOST WHITE" };
static const int k_furColors[6][3] = {
	{ 122, 78, 44 }, { 235, 92, 24 }, { 120, 200, 240 }, { 232, 184, 48 }, { 60, 235, 80 }, { 236, 240, 246 }
};

static void gen_fur(int skin)        /* 32x32: fur strands in the chosen colour */
{
	const int *c = k_furColors[skin];
	for (int y = 0; y < 32; y++)
		for (int x = 0; x < 32; x++) {
			int d = noise_i(9);
			if (((x * 2 + y * 3) % 9) < 2) d -= 38;
			if (((x + y * 5) % 13) == 0)   d += 30;
			if (y < 3) d -= 28;
			g_lin[y * 32 + x] = rgba(c[0] + d, c[1] + d, c[2] + d);
		}
}

/* ---- face texture (64x64).  Painted with soft-edged ellipses on a see-through background.
 *      (x, y) are 0..1 across the texture, y counted from the top.  The face patch (see
 *      build_geometry) wraps this around the front of the head, so eyes / nose / mouth cost
 *      one draw call instead of a pile of little spheres. ---- */
static void tx_px(int x, int y, float r, float g, float b, float a)      /* blend one colour over a texel */
{
	if (x < 0 || y < 0 || x >= 64 || y >= 64 || a <= 0.0f) return;
	u32 t = g_lin[y * 64 + x];
	float r0 = (float)((t >> 24) & 255u), g0 = (float)((t >> 16) & 255u), b0 = (float)((t >> 8) & 255u);
	float a0 = (float)(t & 255u) / 255.0f;
	float w0 = a0 * (1.0f - a), oa = a + w0;
	g_lin[y * 64 + x] = rgba_a((int)((r * a + r0 * w0) / oa + 0.5f), (int)((g * a + g0 * w0) / oa + 0.5f),
	                           (int)((b * a + b0 * w0) / oa + 0.5f), (int)(oa * 255.0f + 0.5f));
}

static void tx_ell(float cx, float cy, float rx, float ry, int r, int g, int b, float soft)
{
	int x0 = (int)((cx - rx) * 64.0f) - 1, x1 = (int)((cx + rx) * 64.0f) + 1;
	int y0 = (int)((cy - ry) * 64.0f) - 1, y1 = (int)((cy + ry) * 64.0f) + 1;
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++) {
			float nx = (((float)x + 0.5f) / 64.0f - cx) / rx, ny = (((float)y + 0.5f) / 64.0f - cy) / ry;
			float d = sqrtf(nx * nx + ny * ny);
			if (d >= 1.0f) continue;
			tx_px(x, y, (float)r, (float)g, (float)b, clampf((1.0f - d) / soft, 0.0f, 1.0f));
		}
}

static void tx_line(float x0, float y0, float x1, float y1, float rad, int r, int g, int b)
{
	for (int i = 0; i <= 24; i++) {
		float t = (float)i / 24.0f;
		tx_ell(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, rad, rad, r, g, b, 0.45f);
	}
}

static void gen_face(bool mon)
{
	for (int i = 0; i < 64 * 64; i++) g_lin[i] = rgba_a(70, 54, 44, 0);     /* see-through, but skin coloured so soft edges never go dark */
	tx_ell(0.50f, 0.40f, 0.47f, 0.27f, 52, 40, 34, 0.30f);                  /* dark mask round the eyes */
	if (mon) tx_ell(0.50f, 0.64f, 0.30f, 0.30f, 96, 62, 52, 0.28f);         /* muzzle */
	else     tx_ell(0.50f, 0.64f, 0.30f, 0.30f, 178, 140, 106, 0.28f);
	if (!mon) {                                                              /* heavy brow */
		tx_line(0.18f, 0.255f, 0.44f, 0.245f, 0.028f, 24, 18, 15);
		tx_line(0.56f, 0.245f, 0.82f, 0.255f, 0.028f, 24, 18, 15);
	} else {                                                                 /* angry brow */
		tx_line(0.16f, 0.21f, 0.44f, 0.31f, 0.034f, 20, 8, 6);
		tx_line(0.56f, 0.31f, 0.84f, 0.21f, 0.034f, 20, 8, 6);
	}
	for (int s = 0; s < 2; s++) {                                            /* eyes */
		float ex = s ? 0.684f : 0.316f, ey = 0.35f, dir = s ? -1.0f : 1.0f;
		if (!mon) {
			tx_ell(ex, ey, 0.092f, 0.082f, 246, 242, 228, 0.14f);            /* white */
			tx_ell(ex + dir * 0.012f, ey + 0.004f, 0.046f, 0.056f, 20, 14, 12, 0.16f);   /* pupil, looking a little inward */
			tx_ell(ex + dir * 0.012f - 0.012f, ey - 0.020f, 0.014f, 0.014f, 255, 255, 255, 0.40f);   /* glint */
		} else {
			tx_ell(ex, ey, 0.092f, 0.070f, 255, 232, 40, 0.14f);             /* glowing yellow */
			tx_ell(ex, ey + 0.002f, 0.014f, 0.062f, 20, 6, 4, 0.20f);        /* slit pupil */
		}
	}
	tx_ell(0.455f, 0.545f, 0.024f, 0.016f, 22, 16, 14, 0.30f);               /* nostrils */
	tx_ell(0.545f, 0.545f, 0.024f, 0.016f, 22, 16, 14, 0.30f);
	if (!mon) {                                                              /* small smile */
		tx_line(0.34f, 0.715f, 0.43f, 0.745f, 0.014f, 40, 24, 20);
		tx_line(0.43f, 0.745f, 0.57f, 0.745f, 0.014f, 40, 24, 20);
		tx_line(0.57f, 0.745f, 0.66f, 0.715f, 0.014f, 40, 24, 20);
	} else {                                                                 /* open mouth with fangs */
		tx_ell(0.50f, 0.745f, 0.20f, 0.085f, 70, 8, 12, 0.18f);
		static const float tx[5] = { 0.36f, 0.43f, 0.50f, 0.57f, 0.64f };
		for (int i = 0; i < 5; i++) {
			tx_ell(tx[i], 0.708f, 0.018f, 0.034f, 245, 240, 225, 0.25f);
			if (i != 2) tx_ell(tx[i], 0.783f, 0.016f, 0.030f, 245, 240, 225, 0.25f);
		}
	}
}

static void gen_void(void)           /* 32x32: near-black fur with purple streaks and a few crimson hairs */
{
	for (int y = 0; y < 32; y++)
		for (int x = 0; x < 32; x++) {
			int d = noise_i(7);
			int r = 30 + d, g = 20 + d / 2, b = 44 + d;
			if (((x * 2 + y * 3) % 9) < 2) { r += 62; g += 14; b += 96; }
			if (((x + y * 5) % 13) == 0)   { r += 90; g -= 8; b -= 10; }
			if (y < 3) { r -= 14; g -= 10; b -= 14; }
			g_lin[y * 32 + x] = rgba(r, g, b);
		}
}

static void gen_face_void(void)      /* the monster face with glowing purple eyes */
{
	gen_face(true);
	for (int s = 0; s < 2; s++) {
		float ex = s ? 0.684f : 0.316f, ey = 0.35f;
		tx_ell(ex, ey, 0.092f, 0.070f, 196, 70, 255, 0.14f);
		tx_ell(ex, ey + 0.002f, 0.014f, 0.062f, 255, 255, 255, 0.20f);
	}
}

static void gen_tile(void)           /* school: cream and grey-green checkered floor */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(4), cx = (x / 32) + (y / 32);
			int r = (cx & 1) ? 214 : 164, g = (cx & 1) ? 210 : 178, b = (cx & 1) ? 190 : 158;
			if ((x % 32) == 0 || (y % 32) == 0) { r -= 54; g -= 54; b -= 50; }
			if ((rnd() % 31u) == 0) { r -= 16; g -= 16; b -= 16; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_locker(void)         /* school: blue metal lockers with vents and handles */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(3), dx = x % 16, r = 52, g = 104, b = 170;
			if (dx == 0 || dx == 15) { r -= 30; g -= 40; b -= 55; }
			if (y < 3 || y > 60) { r -= 20; g -= 26; b -= 36; }
			if (dx >= 4 && dx <= 11 && (y % 2) == 0 && y >= 6 && y < 22) { r -= 28; g -= 36; b -= 50; }
			if (dx >= 11 && dx <= 12 && y >= 32 && y < 40) { r = 205; g = 205; b = 210; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

static void gen_paint(void)          /* school: cream walls with a green band */
{
	for (int y = 0; y < 64; y++)
		for (int x = 0; x < 64; x++) {
			int n = noise_i(4), r = 226, g = 218, b = 178;
			if (y >= 42) { r = 88; g = 132; b = 108; }
			if (y == 41) { r = 60; g = 80; b = 66; }
			if (((x * 7 + y * 13) % 101) < 2) { r -= 26; g -= 26; b -= 24; }
			g_lin[y * 64 + x] = rgba(r + n, g + n, b + n);
		}
}

/* ---- 5x7 pixel font.  Cell 0 = solid block, cell 1 = blank, then k_fontChars. ---- */
static const char k_fontChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?.,:-+/%'()<>=*#[]";
static const u8 k_font[][7] = {
	{ 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, /* A */
	{ 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E }, /* B */
	{ 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E }, /* C */
	{ 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E }, /* D */
	{ 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F }, /* E */
	{ 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 }, /* F */
	{ 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E }, /* G */
	{ 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, /* H */
	{ 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E }, /* I */
	{ 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C }, /* J */
	{ 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 }, /* K */
	{ 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F }, /* L */
	{ 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 }, /* M */
	{ 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 }, /* N */
	{ 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }, /* O */
	{ 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 }, /* P */
	{ 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D }, /* Q */
	{ 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 }, /* R */
	{ 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E }, /* S */
	{ 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 }, /* T */
	{ 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E }, /* U */
	{ 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 }, /* V */
	{ 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 }, /* W */
	{ 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 }, /* X */
	{ 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 }, /* Y */
	{ 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F }, /* Z */
	{ 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, /* 0 */
	{ 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, /* 1 */
	{ 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F }, /* 2 */
	{ 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E }, /* 3 */
	{ 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, /* 4 */
	{ 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E }, /* 5 */
	{ 0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E }, /* 6 */
	{ 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, /* 7 */
	{ 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, /* 8 */
	{ 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E }, /* 9 */
	{ 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 }, /* ! */
	{ 0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 }, /* ? */
	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C }, /* . */
	{ 0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08 }, /* , */
	{ 0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00 }, /* : */
	{ 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 }, /* - */
	{ 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 }, /* + */
	{ 0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10 }, /* / */
	{ 0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13 }, /* % */
	{ 0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 }, /* ' */
	{ 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 }, /* ( */
	{ 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 }, /* ) */
	{ 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 }, /* < */
	{ 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 }, /* > */
	{ 0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00 }, /* = */
	{ 0x00, 0x15, 0x0E, 0x1F, 0x0E, 0x15, 0x00 }, /* * */
	{ 0x0A, 0x1F, 0x0A, 0x0A, 0x1F, 0x0A, 0x00 }, /* # */
	{ 0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E }, /* [ */
	{ 0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E }, /* ] */
};

static int font_cell(char c)
{
	if (c == ' ') return 1;
	if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
	const char *p = strchr(k_fontChars, c);
	if (!p || c == 0) p = strchr(k_fontChars, '?');
	return (int)(p - k_fontChars) + 2;
}

static void gen_font(void)           /* 64x64 atlas: 8x8 cells, 8 per row */
{
	for (int i = 0; i < 64 * 64; i++) g_lin[i] = rgba_a(255, 255, 255, 0);
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) g_lin[y * 64 + x] = rgba(255, 255, 255);   /* cell 0 */
	int n = (int)strlen(k_fontChars);
	for (int i = 0; i < n; i++) {
		int cell = i + 2, ox = (cell % 8) * 8, oy = (cell / 8) * 8;
		for (int y = 0; y < 7; y++)
			for (int x = 0; x < 5; x++)
				if (k_font[i][y] & (1u << (4 - x))) g_lin[(oy + y) * 64 + ox + x] = rgba(255, 255, 255);
	}
}

/* Morton (Z-order) index inside one 8x8 tile */
static u32 morton8(u32 x, u32 y)
{
	return (x & 1u) | ((y & 1u) << 1) | ((x & 2u) << 1) |
	       ((y & 2u) << 2) | ((x & 4u) << 2) | ((y & 4u) << 3);
}

/* linear (row-major) RGBA8 -> PICA200 tiled layout */
static void swizzle_rgba8(u32 *dst, const u32 *src, int w, int h)
{
	int tilesX = w / 8, tilesY = h / 8;
	for (int ty = 0; ty < tilesY; ty++)
		for (int tx = 0; tx < tilesX; tx++) {
			u32 *tile = dst + (u32)(ty * tilesX + tx) * 64u;
			for (int y = 0; y < 8; y++)
				for (int x = 0; x < 8; x++)
					tile[morton8((u32)x, (u32)y)] = src[(ty * 8 + y) * w + (tx * 8 + x)];
		}
}

static bool upload_texture(int idx, int w, int h, bool smooth)
{
	swizzle_rgba8(g_swz, g_lin, w, h);
	C3D_Tex *t = &g_tex[idx];
	if (!C3D_TexInit(t, (u16)w, (u16)h, GPU_RGBA8)) return false;
	C3D_TexUpload(t, g_swz);
	if (smooth) {
		C3D_TexSetFilter(t, GPU_LINEAR, GPU_LINEAR);
		C3D_TexSetWrap(t, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	} else {
		C3D_TexSetFilter(t, GPU_NEAREST, idx == T_FONT ? GPU_NEAREST : GPU_LINEAR);
		C3D_TexSetWrap(t, GPU_REPEAT, GPU_REPEAT);
	}
	return true;
}

static bool build_textures(void)
{
	bool ok = true;
	gen_carpet();     ok &= upload_texture(T_CARPET, 64, 64, false);
	gen_wallpaper();  ok &= upload_texture(T_WALL, 64, 64, false);
	gen_wallpaper2(); ok &= upload_texture(T_WALL2, 64, 64, false);
	gen_concrete();   ok &= upload_texture(T_CONC, 64, 64, false);
	gen_ceiling();    ok &= upload_texture(T_CEIL, 64, 64, false);
	gen_white();      ok &= upload_texture(T_WHITE, 8, 8, false);
	gen_shadow();     ok &= upload_texture(T_SHADOW, 32, 32, true);
	gen_font();       ok &= upload_texture(T_FONT, 64, 64, false);
	for (int i = 0; i < 6; i++) { gen_fur(i); ok &= upload_texture(T_FUR0 + i, 32, 32, false); }
	gen_face(false);  ok &= upload_texture(T_FACE, 64, 64, true);
	gen_face(true);   ok &= upload_texture(T_FACE_M, 64, 64, true);
	gen_wood();       ok &= upload_texture(T_WOOD, 64, 64, false);
	gen_brick();      ok &= upload_texture(T_BRICK, 64, 64, false);
	gen_couch();      ok &= upload_texture(T_COUCH, 64, 64, false);
	gen_rug();        ok &= upload_texture(T_RUG, 64, 64, false);
	gen_blood();      ok &= upload_texture(T_BLOOD, 32, 32, true);
	gen_void();       ok &= upload_texture(T_VOID, 32, 32, false);
	gen_face_void();  ok &= upload_texture(T_FACE_V, 64, 64, true);
	gen_tile();       ok &= upload_texture(T_TILE, 64, 64, false);
	gen_locker();     ok &= upload_texture(T_LOCKER, 64, 64, false);
	gen_paint();      ok &= upload_texture(T_PAINT, 64, 64, false);
	return ok;
}

/* ---------------------------------------------------------------------------
 *  Level.  Three storeys of 12 x 12 cells (3 m each), described by ASCII maps:
 *     '#' wall   '.' floor   ' ' void (no floor: open to the level below)
 *     'p' pillar 'b' block   'n' crawl hole through a wall (1.1 m tall tunnel)
 *  Ramps (two of them) connect the storeys.  Everything becomes solid boxes
 *  (the ramps are boxes tilted about the X axis).
 * ------------------------------------------------------------------------- */
#define NUM_LVL   3
#define LVL_H     3.6f                 /* floor to floor                    */
#define SLAB      0.3f                 /* floor slab thickness              */
#define AIR_H     (LVL_H - SLAB)       /* free height inside a storey       */
#define MAP_W     12
#define MAP_H     12
#define NCELL     (MAP_W * MAP_H)
#define NNODE     (NUM_LVL * NCELL)
#define CELL      3.0f
#define HOLE_H    1.15f                /* crawl hole height                 */
#define HOLE_W    1.2f                 /* crawl hole width                  */

static const char *k_lvl[NUM_LVL][MAP_H] = {
	{ /* ground floor */
		"############",
		"#....#.....#",
		"#.##.#.b...#",
		"#.#.....##.#",
		"#.#.....#..#",
		"#.n.....#.##",
		"#.#.....n..#",
		"#.#.....#.##",
		"#.#...p.#..#",
		"#...nn..#.##",
		"#.#.p.#...##",
		"############",
	},
	{ /* first floor: balcony ring, bridge, east room */
		"############",
		"######     #",
		"######     #",
		"############",
		"####....####",
		"####   ....#",
		"####   .#..#",
		"####....#..#",
		"#########..#",
		"############",
		"############",
		"############",
	},
	{ /* second floor: the tower */
		"############",
		"############",
		"############",
		"#########..#",
		"####    #..#",
		"####    ## #",
		"####    ## #",
		"####    ####",
		"############",
		"############",
		"############",
		"############",
	}
};

/* a ramp climbs 3 cells along Z: cells A,B,C on level lvl, exit cell D on lvl+1.
 * dz = -1 climbs toward -Z (north), +1 toward +Z. */
typedef struct { int lvl, cx, czA, dz; } RampDef;
#define NUM_RAMPS 2
static const RampDef k_ramps[NUM_RAMPS] = { { 0, 4, 7, -1 }, { 1, 10, 7, -1 } };

static char map_ch(int L, int cx, int cz)
{
	if (L < 0 || L >= NUM_LVL || cx < 0 || cz < 0 || cx >= MAP_W || cz >= MAP_H) return '#';
	return k_lvl[L][cz][cx];
}
static float lvl_y(int L)     { return (float)L * LVL_H; }
static float cell_x(float cx) { return (cx - (float)MAP_W * 0.5f + 0.5f) * CELL; }
static float cell_z(float cz) { return (cz - (float)MAP_H * 0.5f + 0.5f) * CELL; }

typedef struct {
	V3    c;          /* centre                                   */
	V3    h;          /* half extents (local)                     */
	float cs, sn;     /* cos / sin of the X-axis tilt             */
	int   tex, tTop, tBot;   /* side / top / bottom texture (-1 = side texture) */
	float tile;       /* metres per texture repeat                */
	float br;         /* bounding-sphere radius (quick reject)    */
	int   zone;       /* 0 = backrooms, 1 = hangout               */
} Solid;

#define MAX_SOLIDS 700
static Solid g_solids[MAX_SOLIDS];
static int   g_nSolids;

static int g_buildZone = 0;

/* words painted on a wall (the hangout signs) */
typedef struct { char text[16]; V3 c, right; float h, r, g, b; int zone; } SignDef;
#define MAX_SIGNS 16
static SignDef g_signs[MAX_SIGNS];
static int g_nSigns = 0;
static void add_sign(const char *text, V3 c, V3 right, float h, float r, float g, float b)
{
	if (g_nSigns >= MAX_SIGNS) return;
	SignDef *s = &g_signs[g_nSigns++];
	snprintf(s->text, sizeof(s->text), "%s", text);
	s->c = c; s->right = right; s->h = h; s->r = r; s->g = g; s->b = b; s->zone = g_buildZone;
}

static void add_solid(int tex, int tTop, int tBot, float cx, float cy, float cz,
                      float hx, float hy, float hz, float angle, float tile)
{
	if (g_nSolids >= MAX_SOLIDS) return;
	Solid *s = &g_solids[g_nSolids++];
	s->c = v3(cx, cy, cz);
	s->h = v3(hx, hy, hz);
	s->cs = cosf(angle);
	s->sn = sinf(angle);
	s->tex = tex; s->tTop = tTop; s->tBot = tBot;
	s->tile = tile;
	s->br = sqrtf(hx * hx + hy * hy + hz * hz);
	s->zone = g_buildZone;
}

/* ---------------------------------------------------------------------------
 *  Collision broad-phase.  For every 3 m cell of the map this keeps the list of solids that
 *  can touch a ball (up to GRID_PAD in size) whose centre is in that cell.  A collision test
 *  then looks at a handful of solids instead of all of them.  The answers are exactly the
 *  same as testing everything - the lists only leave out solids that are too far to matter.
 * ------------------------------------------------------------------------- */
#define GRID_PAD   0.8f
#define GRID_POOL  12000
static short g_gridPool[4][GRID_POOL];
static short g_gridStart[4][MAP_H][MAP_W], g_gridCnt[4][MAP_H][MAP_W];
static short g_allSolids[4][MAX_SOLIDS];
static int   g_nZoneSolids[4];
static bool  g_gridOK[4] = { false, false, false, false };
static int   g_zone = 0;            /* the place you are in right now: 0 = backrooms (the game), 1 = hangout, 2 = school, 3 = sandbox */

static void build_grid(int zn)
{
	int total = 0, nz = 0;
	g_gridOK[zn] = true;
	for (int i = 0; i < g_nSolids; i++) if (g_solids[i].zone == zn) g_allSolids[zn][nz++] = (short)i;
	g_nZoneSolids[zn] = nz;
	for (int cz = 0; cz < MAP_H; cz++)
		for (int cx = 0; cx < MAP_W; cx++) {
			/* the outermost cells reach out to infinity, so a ball outside the map is still covered */
			float x0 = (cx == 0) ? -1e9f : ((float)cx - (float)MAP_W * 0.5f) * CELL;
			float x1 = (cx == MAP_W - 1) ? 1e9f : ((float)cx + 1.0f - (float)MAP_W * 0.5f) * CELL;
			float z0 = (cz == 0) ? -1e9f : ((float)cz - (float)MAP_H * 0.5f) * CELL;
			float z1 = (cz == MAP_H - 1) ? 1e9f : ((float)cz + 1.0f - (float)MAP_H * 0.5f) * CELL;
			g_gridStart[zn][cz][cx] = (short)total;
			int n = 0;
			for (int i = 0; i < g_nSolids; i++) {
				const Solid *so = &g_solids[i];
				if (so->zone != zn) continue;
				float ex = so->h.x;                                              /* footprint of the (tilted) box */
				float ez = fabsf(so->sn) * so->h.y + fabsf(so->cs) * so->h.z;
				if (so->c.x + ex + GRID_PAD < x0 || so->c.x - ex - GRID_PAD > x1) continue;
				if (so->c.z + ez + GRID_PAD < z0 || so->c.z - ez - GRID_PAD > z1) continue;
				if (total >= GRID_POOL) { g_gridOK[zn] = false; return; }       /* never happens; falls back to testing everything */
				g_gridPool[zn][total++] = (short)i;
				n++;
			}
			g_gridCnt[zn][cz][cx] = (short)n;
		}
}

/* the solids worth testing for a ball centred at p (in the place you are in) */
static inline int grid_list(V3 p, const short **out)
{
	const int z = g_zone;
	if (!g_gridOK[z]) { *out = g_allSolids[z]; return g_nZoneSolids[z]; }
	int cx = clampi((int)floorf(p.x / CELL + (float)MAP_W * 0.5f), 0, MAP_W - 1);
	int cz = clampi((int)floorf(p.z / CELL + (float)MAP_H * 0.5f), 0, MAP_H - 1);
	*out = &g_gridPool[z][g_gridStart[z][cz][cx]];
	return g_gridCnt[z][cz][cx];
}

/* greedy rectangle merge of a cell mask -> few big boxes */
static void merge_rects(bool m[MAP_H][MAP_W], int L, int kind)
{
	static bool done[MAP_H][MAP_W];
	memset(done, 0, sizeof(done));
	for (int cz = 0; cz < MAP_H; cz++)
		for (int cx = 0; cx < MAP_W; cx++) {
			if (!m[cz][cx] || done[cz][cx]) continue;
			int w = 1, h = 1;
			while (cx + w < MAP_W && m[cz][cx + w] && !done[cz][cx + w]) w++;
			for (;;) {
				if (cz + h >= MAP_H) break;
				bool ok = true;
				for (int i = 0; i < w; i++) if (!m[cz + h][cx + i] || done[cz + h][cx + i]) ok = false;
				if (!ok) break;
				h++;
			}
			for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) done[cz + j][cx + i] = true;
			float px = cell_x((float)cx + (float)(w - 1) * 0.5f), pz = cell_z((float)cz + (float)(h - 1) * 0.5f);
			float hx = (float)w * CELL * 0.5f, hz = (float)h * CELL * 0.5f;
			float yL = lvl_y(L);
			if (kind == 0) {                                   /* wall block */
				float yb = (L == 0) ? 0.0f : yL - SLAB, yt = yL + AIR_H;
				add_solid(L == 0 ? T_WALL : T_WALL2, T_CEIL, T_CEIL, px, (yb + yt) * 0.5f, pz, hx, (yt - yb) * 0.5f, hz, 0.0f, 2.0f);
			} else {                                           /* floor slab */
				add_solid(T_CONC, T_CARPET, T_CEIL, px, yL - SLAB * 0.5f, pz, hx, SLAB * 0.5f, hz, 0.0f, 2.0f);
			}
		}
}

/* ---------------------------------------------------------------------------
 *  THE HANGOUT.  A separate place (zone 1) that shares the world coordinates with the backrooms but is never
 *  loaded together with them: a brick room 24 x 24 m with a lounge (two couches, a table), a shop counter, a few
 *  platforms to climb on and a PORTAL to the monster game.  It is only a place to hang out: there are no rounds in here.
 * ------------------------------------------------------------------------- */
#define LOBBY_R         12.0f
#define LOBBY_H         6.0f
#define PORTAL_X        5.5f
#define PORTAL_Z        (-10.4f)
#define PORTAL_RADIUS   1.7f

/* the SCHOOL: the second map of the monster game (zone 2).  A plus-shaped hallway with lockers, four classrooms with windows, closets and
 * shelves to climb, a stage and cafeteria tables.  Online rounds are played in the backrooms or here (the players vote, see below). */
#define SCHOOL_H        3.4f
static V3 school_spawn(void) { return v3(0.0f, 0.9f, 5.0f); }

/* the SANDBOX (zone 3): a big open arena where anybody can be the monster, you respawn and you can spawn little props.
 * In the hangout a doorway in the south wall leads in; the exit door in the arena's south wall leads back. */
#define SBX_PX          0.0f        /* hangout: the sandbox doorway         */
#define SBX_PZ          10.4f
#define SBX_RADIUS      1.5f
#define SBX_EX          0.0f        /* sandbox: the exit door               */
#define SBX_EZ          15.6f
static V3 sandbox_spawn(int id) { return v3(-3.0f + 1.2f * (float)(((id % 6) + 6) % 6), 0.9f, 8.0f); }

/* where somebody starts a round in the school: the monster in the middle, everybody else in one of 12 spots in the classrooms
 * (every 3DS works out its own spot from the round's seed and its player number, so no two players share one) */
static V3 school_round_spawn(int seed, int id, bool monster)
{
	if (monster) return v3(0.0f, 0.9f, 0.0f);
	int idx = ((seed & 255) + id * 5) % 12;
	int q = idx / 3, k = idx % 3;
	float sx = (q & 1) ? -1.0f : 1.0f, sz = (q & 2) ? -1.0f : 1.0f;
	static const float lx[3] = { 6.0f, 15.5f, 4.5f }, lz[3] = { 5.0f, 6.0f, 15.5f };
	return v3(sx * lx[k], 0.9f, sz * lz[k]);
}

static V3 lobby_spawn(int id)
{
	return v3(-3.0f + 1.2f * (float)(((id % 6) + 6) % 6), 0.9f, 7.0f);
}

static void build_lobby(void)
{
	const float R = LOBBY_R, H = LOBBY_H;
	add_solid(T_CONC, T_WOOD, T_CONC, 0, -0.5f, 0, R + 1.0f, 0.5f, R + 1.0f, 0, 3.0f);                  /* wooden floor */
	add_solid(T_CEIL, T_CEIL, T_CEIL, 0, H + 0.25f, 0, R + 1.0f, 0.25f, R + 1.0f, 0, 2.0f);              /* ceiling */
	add_solid(T_BRICK, T_CEIL, T_CEIL, 0, H * 0.5f, -R - 0.5f, R + 1.0f, H * 0.5f, 0.5f, 0, 3.0f);       /* four brick walls */
	add_solid(T_BRICK, T_CEIL, T_CEIL, 0, H * 0.5f,  R + 0.5f, R + 1.0f, H * 0.5f, 0.5f, 0, 3.0f);
	add_solid(T_BRICK, T_CEIL, T_CEIL, -R - 0.5f, H * 0.5f, 0, 0.5f, H * 0.5f, R + 1.0f, 0, 3.0f);
	add_solid(T_BRICK, T_CEIL, T_CEIL,  R + 0.5f, H * 0.5f, 0, 0.5f, H * 0.5f, R + 1.0f, 0, 3.0f);
	add_solid(T_RUG, T_RUG, T_RUG, 0, 0.02f, 1.0f, 4.0f, 0.02f, 3.5f, 0, 2.0f);                          /* big rug in the middle */

	/* lounge: two couches facing each other over a table, a sign above, two beanbags */
	add_solid(T_COUCH, -1, -1, -6.0f, 0.25f, -10.9f, 1.6f, 0.25f, 0.6f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -6.0f, 0.75f, -11.7f, 2.0f, 0.50f, 0.2f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -7.8f, 0.40f, -10.9f, 0.2f, 0.40f, 0.6f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -4.2f, 0.40f, -10.9f, 0.2f, 0.40f, 0.6f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -6.0f, 0.25f, -6.4f, 1.6f, 0.25f, 0.6f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -6.0f, 0.75f, -5.3f, 2.0f, 0.50f, 0.2f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -7.8f, 0.40f, -6.4f, 0.2f, 0.40f, 0.6f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -4.2f, 0.40f, -6.4f, 0.2f, 0.40f, 0.6f, 0, 1.5f);
	add_solid(T_WOOD, T_WOOD, -1, -6.0f, 0.20f, -8.65f, 1.0f, 0.20f, 0.5f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -10.2f, 0.30f, -8.6f, 0.45f, 0.30f, 0.45f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, -2.6f, 0.30f, -8.6f, 0.45f, 0.30f, 0.45f, 0, 1.5f);
	add_solid(T_WOOD, -1, -1, -6.0f, 3.4f, -11.85f, 2.3f, 0.5f, 0.1f, 0, 2.0f);
	add_sign("HANGOUT", v3(-6.0f, 3.4f, -11.735f), v3(1, 0, 0), 0.7f, 1.0f, 0.86f, 0.25f);

	/* shop: counter, shelves behind it, a red awning and a hanging sign */
	add_solid(T_WOOD, T_CONC, -1, 9.0f, 0.55f, 0.0f, 0.5f, 0.55f, 3.2f, 0, 2.0f);
	for (int i = 0; i < 3; i++) add_solid(T_WOOD, -1, -1, 11.4f, 1.0f + 0.8f * (float)i, 0.0f, 0.5f, 0.05f, 4.2f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, 11.4f, 1.5f, -4.2f, 0.5f, 1.5f, 0.08f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, 11.4f, 1.5f,  4.2f, 0.5f, 1.5f, 0.08f, 0, 2.0f);
	add_solid(T_COUCH, -1, -1, 9.5f, 3.3f, 0.0f, 2.2f, 0.1f, 4.4f, 0, 1.5f);
	add_solid(T_WOOD, -1, -1, 7.5f, 1.6f, -4.2f, 0.12f, 1.6f, 0.12f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, 7.5f, 1.6f,  4.2f, 0.12f, 1.6f, 0.12f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, 7.45f, 4.1f, 0.0f, 0.08f, 0.5f, 2.0f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, 7.45f, 5.3f, -1.7f, 0.04f, 0.7f, 0.04f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, 7.45f, 5.3f,  1.7f, 0.04f, 0.7f, 0.04f, 0, 2.0f);
	add_solid(T_CONC, -1, -1, 6.3f, 0.45f, -1.6f, 0.35f, 0.45f, 0.35f, 0, 1.5f);                         /* two display stands */
	add_solid(T_CONC, -1, -1, 6.3f, 0.45f,  1.6f, 0.35f, 0.45f, 0.35f, 0, 1.5f);
	add_sign("SHOP", v3(7.36f, 4.1f, 0.0f), v3(0, 0, 1), 0.8f, 1.0f, 0.86f, 0.25f);
	add_solid(T_RUG, T_RUG, T_RUG, 7.2f, 0.02f, 0.0f, 1.4f, 0.02f, 3.4f, 0, 2.0f);                        /* the shop mat: stand here and press B */

	/* the portal to the monster game: a doorway in the north wall with a mat in front of it */
	add_solid(T_WOOD, -1, -1, PORTAL_X - 1.7f, 1.5f, -11.65f, 0.25f, 1.5f, 0.3f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, PORTAL_X + 1.7f, 1.5f, -11.65f, 0.25f, 1.5f, 0.3f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, PORTAL_X, 3.15f, -11.65f, 2.0f, 0.15f, 0.3f, 0, 2.0f);
	add_solid(T_RUG, -1, -1, PORTAL_X, 1.5f, -11.9f, 1.5f, 1.5f, 0.08f, 0, 1.5f);
	add_solid(T_WOOD, -1, -1, PORTAL_X, 4.2f, -11.85f, 2.5f, 0.5f, 0.1f, 0, 2.0f);
	add_solid(T_RUG, T_RUG, T_RUG, PORTAL_X, 0.02f, PORTAL_Z, 1.7f, 0.02f, 1.2f, 0, 1.5f);
	add_sign("MONSTER TAG", v3(PORTAL_X, 4.2f, -11.735f), v3(1, 0, 0), 0.5f, 1.0f, 0.25f, 0.15f);

	/* things to climb and bounce off */
	add_solid(T_CONC, -1, -1, -9.5f, 0.4f, 7.0f, 2.5f, 0.4f, 2.0f, 0, 2.0f);
	add_solid(T_CONC, -1, -1, -10.5f, 0.8f, 10.0f, 1.5f, 0.8f, 1.5f, 0, 2.0f);
	add_solid(T_BRICK, T_CEIL, T_CEIL, 5.0f, 3.0f, 9.5f, 0.4f, 3.0f, 0.4f, 0, 2.0f);
	add_solid(T_BRICK, T_CEIL, T_CEIL, -5.0f, 3.0f, 9.5f, 0.4f, 3.0f, 0.4f, 0, 2.0f);
	add_solid(T_COUCH, -1, -1, 3.5f, 0.30f, -6.0f, 0.45f, 0.30f, 0.45f, 0, 1.5f);
	add_solid(T_COUCH, -1, -1, 1.8f, 0.30f, -7.2f, 0.45f, 0.30f, 0.45f, 0, 1.5f);

	/* the doorway to the SANDBOX (south wall) */
	add_solid(T_WOOD, -1, -1, SBX_PX - 1.7f, 1.5f, 11.65f, 0.25f, 1.5f, 0.3f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, SBX_PX + 1.7f, 1.5f, 11.65f, 0.25f, 1.5f, 0.3f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, SBX_PX, 3.15f, 11.65f, 2.0f, 0.15f, 0.3f, 0, 2.0f);
	add_solid(T_PAINT, -1, -1, SBX_PX, 1.5f, 11.9f, 1.5f, 1.5f, 0.08f, 0, 2.0f);
	add_solid(T_WOOD, -1, -1, SBX_PX, 4.2f, 11.85f, 2.5f, 0.5f, 0.1f, 0, 2.0f);
	add_solid(T_RUG, T_RUG, T_RUG, SBX_PX, 0.02f, SBX_PZ, 1.7f, 0.02f, 1.2f, 0, 1.5f);
	add_sign("SANDBOX", v3(SBX_PX, 4.2f, 11.735f), v3(-1, 0, 0), 0.5f, 0.55f, 1.0f, 0.55f);

}

/* a box from corner (x0,y0,z0) to corner (x1,y1,z1) */
static void sbox(int tex, int tT, int tB, float x0, float y0, float z0, float x1, float y1, float z1, float tile)
{
	add_solid(tex, tT, tB, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, (z0 + z1) * 0.5f, (x1 - x0) * 0.5f, (y1 - y0) * 0.5f, (z1 - z0) * 0.5f, 0.0f, tile);
}

/* the same, mirrored into one of the four corners of the school (sx / sz = +1 or -1) */
static void qbox(int sx, int sz, int tex, int tT, int tB, float x0, float y0, float z0, float x1, float y1, float z1, float tile)
{
	float ax = sx > 0 ? x0 : -x1, bx = sx > 0 ? x1 : -x0;
	float az = sz > 0 ? z0 : -z1, bz = sz > 0 ? z1 : -z0;
	sbox(tex, tT, tB, ax, y0, az, bx, y1, bz, tile);
}

/* one classroom + the lockers outside it (drawn for the corner x > 0, z > 0 and mirrored) */
static void school_room(int sx, int sz, int room)
{
	const float H = SCHOOL_H;
#define PW(x0, y0, z0, x1, y1, z1) qbox(sx, sz, T_PAINT, T_PAINT, T_PAINT, x0, y0, z0, x1, y1, z1, 2.0f)
#define LK(x0, z0, x1, z1) qbox(sx, sz, T_LOCKER, -1, -1, x0, 0.0f, z0, x1, 2.1f, z1, 1.2f)
	/* wall to the north-south hallway: a door at z 7..9 and a window (to climb through) at z 11.5..13.5 */
	PW(2.0f, 0.0f, 2.0f, 3.0f, H, 7.0f);
	PW(2.0f, 2.4f, 7.0f, 3.0f, H, 9.0f);
	PW(2.0f, 0.0f, 9.0f, 3.0f, H, 11.5f);
	PW(2.0f, 0.0f, 11.5f, 3.0f, 1.0f, 13.5f);
	PW(2.0f, 2.0f, 11.5f, 3.0f, H, 13.5f);
	PW(2.0f, 0.0f, 13.5f, 3.0f, H, 18.0f);
	/* wall to the east-west hallway: a door at x 11..13 and a window at x 15..17 */
	PW(3.0f, 0.0f, 2.0f, 11.0f, H, 3.0f);
	PW(11.0f, 2.4f, 2.0f, 13.0f, H, 3.0f);
	PW(13.0f, 0.0f, 2.0f, 15.0f, H, 3.0f);
	PW(15.0f, 0.0f, 2.0f, 17.0f, 1.0f, 3.0f);
	PW(15.0f, 2.0f, 2.0f, 17.0f, H, 3.0f);
	PW(17.0f, 0.0f, 2.0f, 18.0f, H, 3.0f);
	/* lockers along both hallways (with gaps in front of the doors and windows) */
	LK(3.0f, 1.45f, 10.6f, 2.0f);
	LK(13.4f, 1.45f, 14.9f, 2.0f);
	LK(17.1f, 1.45f, 18.0f, 2.0f);
	LK(1.45f, 3.0f, 2.0f, 6.6f);
	LK(1.45f, 9.4f, 2.0f, 11.4f);
	LK(1.45f, 13.6f, 2.0f, 18.0f);
	/* a supply closet in the far corner, with a door */
	PW(15.5f, 0.0f, 15.5f, 16.0f, H, 16.5f);
	PW(15.5f, 2.4f, 16.5f, 16.0f, H, 17.5f);
	PW(15.5f, 0.0f, 17.5f, 16.0f, H, 18.0f);
	PW(16.0f, 0.0f, 15.5f, 18.0f, H, 16.0f);
	qbox(sx, sz, T_WOOD, T_WOOD, T_WOOD, 16.6f, 0.0f, 17.2f, 17.9f, 1.2f, 17.9f, 1.5f);
	/* shelves stacked like steps by the side wall */
	qbox(sx, sz, T_WOOD, T_WOOD, T_WOOD, 16.6f, 0.0f, 5.0f, 18.0f, 0.9f, 8.0f, 1.5f);
	qbox(sx, sz, T_WOOD, T_WOOD, T_WOOD, 17.3f, 0.9f, 5.0f, 18.0f, 1.8f, 8.0f, 1.5f);
	qbox(sx, sz, T_WOOD, -1, -1, 5.0f, 0.9f, 17.7f, 15.0f, 2.6f, 17.95f, 2.0f);            /* the board */
	qbox(sx, sz, T_WOOD, T_WOOD, T_WOOD, 9.2f, 0.0f, 16.2f, 10.8f, 0.85f, 16.95f, 1.5f);   /* teacher's desk */
	for (int r = 0; r < 3; r++)                                                            /* student desks */
		for (int c = 0; c < 4; c++) {
			float dx = 5.5f + 3.0f * (float)c, dz = 9.5f + 2.5f * (float)r;
			qbox(sx, sz, T_WOOD, T_WOOD, T_WOOD, dx - 0.45f, 0.72f, dz - 0.3f, dx + 0.45f, 0.78f, dz + 0.3f, 1.5f);
			qbox(sx, sz, T_CONC, -1, -1, dx - 0.05f, 0.0f, dz - 0.05f, dx + 0.05f, 0.72f, dz + 0.05f, 1.5f);
		}
#undef PW
#undef LK
	{
		char t[16];
		snprintf(t, sizeof(t), "ROOM %d", room);
		add_sign(t, v3((float)sx * 10.0f, 2.0f, (float)sz * 17.685f), v3(-(float)sz, 0, 0), 0.45f, 0.95f, 0.95f, 0.88f);
	}
}

static void build_school(void)
{
	const float H = SCHOOL_H;
	sbox(T_CONC, T_TILE, T_CONC, -19.0f, -1.0f, -19.0f, 19.0f, 0.0f, 19.0f, 2.0f);         /* tiled floor */
	sbox(T_CEIL, T_CEIL, T_CEIL, -19.0f, H, -19.0f, 19.0f, H + 0.5f, 19.0f, 2.0f);         /* ceiling */
	sbox(T_PAINT, T_PAINT, T_PAINT, -19.0f, 0.0f, -19.0f, 19.0f, H, -18.0f, 2.0f);         /* outer walls */
	sbox(T_PAINT, T_PAINT, T_PAINT, -19.0f, 0.0f, 18.0f, 19.0f, H, 19.0f, 2.0f);
	sbox(T_PAINT, T_PAINT, T_PAINT, -19.0f, 0.0f, -18.0f, -18.0f, H, 18.0f, 2.0f);
	sbox(T_PAINT, T_PAINT, T_PAINT, 18.0f, 0.0f, -18.0f, 19.0f, H, 18.0f, 2.0f);
	school_room(1, 1, 1);
	school_room(-1, 1, 2);
	school_room(1, -1, 3);
	school_room(-1, -1, 4);
	for (int i = 0; i < 4; i++) {                                                          /* pillars round the middle crossing */
		float px = (i & 1) ? -1.5f : 1.5f, pz = (i & 2) ? -1.5f : 1.5f;
		sbox(T_PAINT, T_PAINT, T_PAINT, px - 0.25f, 0.0f, pz - 0.25f, px + 0.25f, H, pz + 0.25f, 2.0f);
	}
	/* a stage with two steps at the north end, under a banner */
	sbox(T_WOOD, -1, -1, -2.0f, 2.2f, -18.0f, 2.0f, 3.0f, -17.9f, 2.0f);
	add_sign("SCHOOL", v3(0.0f, 2.6f, -17.885f), v3(1, 0, 0), 0.5f, 1.0f, 0.86f, 0.25f);
	sbox(T_CONC, T_WOOD, T_CONC, -1.45f, 0.0f, -17.9f, 1.45f, 0.9f, -16.6f, 2.0f);
	sbox(T_CONC, T_WOOD, T_CONC, -1.45f, 0.0f, -16.6f, 1.45f, 0.45f, -15.6f, 2.0f);
	/* cafeteria tables at both ends of the long hallway */
	for (int sd = -1; sd <= 1; sd += 2) {
		float a = (sd > 0) ? 14.5f : -16.5f;
		sbox(T_WOOD, T_WOOD, T_WOOD, a, 0.7f, -0.4f, a + 2.0f, 0.78f, 0.4f, 1.5f);
		sbox(T_WOOD, -1, -1, a + 0.4f, 0.0f, -0.3f, a + 1.6f, 0.7f, 0.3f, 1.5f);
	}
	/* the exit door at the south end (only decoration) */
	sbox(T_WOOD, -1, -1, -1.3f, 0.0f, 17.8f, -1.0f, 2.9f, 18.0f, 2.0f);
	sbox(T_WOOD, -1, -1, 1.0f, 0.0f, 17.8f, 1.3f, 2.9f, 18.0f, 2.0f);
	sbox(T_WOOD, -1, -1, -1.3f, 2.7f, 17.8f, 1.3f, 2.9f, 18.0f, 2.0f);
	sbox(T_PAINT, -1, -1, -1.0f, 0.0f, 17.9f, 1.0f, 2.7f, 18.0f, 2.0f);
	sbox(T_WOOD, -1, -1, -1.5f, 3.0f, 17.8f, 1.5f, 3.45f, 18.0f, 2.0f);
	add_sign("EXIT", v3(0.0f, 3.225f, 17.785f), v3(-1, 0, 0), 0.38f, 1.0f, 1.0f, 0.4f);
}

/* a ramp that climbs toward -Z: its low end is at z = zLow (floor level), it is `run` long and `rise` high */
static void sramp(float cx, float zLow, float run, float rise, float halfW)
{
	float ang = atanf(rise / run);
	float cs = cosf(ang), sn = sinf(ang), hy = 0.25f, hz = 0.5f * sqrtf(run * run + rise * rise);
	V3 n = v3(0.0f, cs, sn);
	V3 mid = v3(cx, rise * 0.5f, zLow - run * 0.5f);
	V3 c = v3sub(mid, v3mul(n, hy));
	add_solid(T_CONC, -1, -1, c.x, c.y, c.z, halfW, hy, hz, ang, 2.0f);
}

static void build_sandbox(void)
{
	const float H = 14.0f;
	sbox(T_CONC, T_TILE, T_CONC, -19.0f, -1.0f, -19.0f, 19.0f, 0.0f, 19.0f, 2.0f);          /* floor */
	sbox(T_CEIL, T_CEIL, T_CEIL, -19.0f, H, -19.0f, 19.0f, H + 0.5f, 19.0f, 2.0f);          /* ceiling */
	sbox(T_BRICK, T_CEIL, T_CEIL, -19.0f, 0.0f, -19.0f, 19.0f, H, -18.0f, 3.0f);            /* walls */
	sbox(T_BRICK, T_CEIL, T_CEIL, -19.0f, 0.0f, 18.0f, 19.0f, H, 19.0f, 3.0f);
	sbox(T_BRICK, T_CEIL, T_CEIL, -19.0f, 0.0f, -18.0f, -18.0f, H, 18.0f, 3.0f);
	sbox(T_BRICK, T_CEIL, T_CEIL, 18.0f, 0.0f, -18.0f, 19.0f, H, 18.0f, 3.0f);
	sbox(T_CONC, T_WOOD, T_CONC, -13.0f, 0.0f, -17.0f, -3.0f, 3.0f, -9.0f, 2.0f);           /* a high platform with a ramp up to it */
	sramp(-8.0f, 1.0f, 10.0f, 3.0f, 1.4f);
	for (int i = 0; i < 4; i++)                                                              /* steps on the east side */
		sbox(T_CONC, T_WOOD, T_CONC, 8.0f + 1.5f * (float)i, 0.0f, -4.0f, 14.0f, 0.5f * (float)(i + 1), 4.0f, 2.0f);
	static const float px[4] = { 6.0f, -6.0f, 14.0f, -14.0f }, pz[4] = { -8.0f, 6.0f, 12.0f, 12.0f };
	for (int i = 0; i < 4; i++)                                                              /* tall pillars */
		sbox(T_BRICK, T_CEIL, T_CEIL, px[i] - 0.5f, 0.0f, pz[i] - 0.5f, px[i] + 0.5f, 6.0f, pz[i] + 0.5f, 2.0f);
	sbox(T_BRICK, T_CEIL, T_BRICK, 3.0f, 0.0f, 10.0f, 11.0f, 2.5f, 10.6f, 2.0f);             /* low walls to hide behind */
	sbox(T_BRICK, T_CEIL, T_BRICK, -11.0f, 0.0f, -2.0f, -10.4f, 2.5f, 6.0f, 2.0f);
	sbox(T_WOOD, T_WOOD, T_WOOD, 4.0f, 2.0f, -6.0f, 8.0f, 2.3f, -2.0f, 2.0f);               /* floating slabs to jump between */
	sbox(T_WOOD, T_WOOD, T_WOOD, 12.0f, 3.5f, -14.0f, 16.0f, 3.8f, -10.0f, 2.0f);
	sbox(T_WOOD, T_WOOD, T_WOOD, -4.0f, 2.5f, 2.0f, 0.0f, 2.8f, 6.0f, 2.0f);
	sbox(T_WOOD, -1, -1, -4.0f, 4.0f, -18.0f, 4.0f, 5.0f, -17.9f, 2.0f);                    /* banner */
	add_sign("SANDBOX", v3(0.0f, 4.5f, -17.885f), v3(1, 0, 0), 0.9f, 0.55f, 1.0f, 0.55f);
	sbox(T_WOOD, -1, -1, -1.3f, 0.0f, 17.8f, -1.0f, 2.9f, 18.0f, 2.0f);                     /* the exit door */
	sbox(T_WOOD, -1, -1, 1.0f, 0.0f, 17.8f, 1.3f, 2.9f, 18.0f, 2.0f);
	sbox(T_WOOD, -1, -1, -1.3f, 2.7f, 17.8f, 1.3f, 2.9f, 18.0f, 2.0f);
	sbox(T_PAINT, -1, -1, -1.0f, 0.0f, 17.9f, 1.0f, 2.7f, 18.0f, 2.0f);
	sbox(T_WOOD, -1, -1, -1.5f, 3.0f, 17.8f, 1.5f, 3.45f, 18.0f, 2.0f);
	add_sign("EXIT", v3(0.0f, 3.225f, 17.785f), v3(-1, 0, 0), 0.38f, 1.0f, 1.0f, 0.4f);
	sbox(T_RUG, T_RUG, T_RUG, -1.2f, 0.0f, 14.4f, 1.2f, 0.04f, 16.8f, 1.5f);
}

static void build_level(void)
{
	static bool mask[MAP_H][MAP_W];
	g_nSolids = 0;
	g_nSigns = 0;
	g_buildZone = 0;
	float W = (float)MAP_W * CELL, Hh = (float)MAP_H * CELL;
	add_solid(T_CONC, T_CARPET, T_CONC, 0.0f, -0.5f, 0.0f, W * 0.5f + 1.0f, 0.5f, Hh * 0.5f + 1.0f, 0.0f, 2.0f);   /* floor */
	float topY = lvl_y(NUM_LVL - 1) + AIR_H;
	add_solid(T_CONC, T_CONC, T_CEIL, 0.0f, topY + 0.3f, 0.0f, W * 0.5f + 1.0f, 0.3f, Hh * 0.5f + 1.0f, 0.0f, 2.0f); /* top cap */

	for (int L = 0; L < NUM_LVL; L++) {
		for (int cz = 0; cz < MAP_H; cz++) for (int cx = 0; cx < MAP_W; cx++) mask[cz][cx] = (map_ch(L, cx, cz) == '#');
		merge_rects(mask, L, 0);
		if (L > 0) {
			for (int cz = 0; cz < MAP_H; cz++)
				for (int cx = 0; cx < MAP_W; cx++) {
					char ch = map_ch(L, cx, cz);
					mask[cz][cx] = (ch != '#' && ch != ' ');
				}
			merge_rects(mask, L, 1);
		}
		float yL = lvl_y(L);
		int wallTex = (L == 0) ? T_WALL : T_WALL2;
		for (int cz = 0; cz < MAP_H; cz++)
			for (int cx = 0; cx < MAP_W; cx++) {
				char ch = map_ch(L, cx, cz);
				float px = cell_x((float)cx), pz = cell_z((float)cz);
				if (ch == 'p') {
					add_solid(wallTex, T_CEIL, T_CEIL, px + 0.9f, yL + AIR_H * 0.5f, pz + 0.9f, 0.35f, AIR_H * 0.5f, 0.35f, 0.0f, 1.5f);
				} else if (ch == 'b') {
					add_solid(T_CONC, -1, -1, px, yL + 0.6f, pz, 0.8f, 0.6f, 0.8f, 0.0f, 1.5f);
				} else if (ch == 'n') {                        /* wall with a small tunnel through it */
					bool alongX = (map_ch(L, cx - 1, cz) != '#' && map_ch(L, cx + 1, cz) != '#');
					float hh = CELL * 0.5f, hw = HOLE_W * 0.5f, sideW = (hh - hw) * 0.5f;
					float topH = (AIR_H - HOLE_H) * 0.5f;
					add_solid(wallTex, T_CEIL, T_CEIL, px, yL + HOLE_H + topH, pz, hh, topH, hh, 0.0f, 2.0f);
					if (alongX) {
						add_solid(wallTex, T_CEIL, T_CEIL, px, yL + HOLE_H * 0.5f, pz - hw - sideW, hh, HOLE_H * 0.5f, sideW, 0.0f, 2.0f);
						add_solid(wallTex, T_CEIL, T_CEIL, px, yL + HOLE_H * 0.5f, pz + hw + sideW, hh, HOLE_H * 0.5f, sideW, 0.0f, 2.0f);
					} else {
						add_solid(wallTex, T_CEIL, T_CEIL, px - hw - sideW, yL + HOLE_H * 0.5f, pz, sideW, HOLE_H * 0.5f, hh, 0.0f, 2.0f);
						add_solid(wallTex, T_CEIL, T_CEIL, px + hw + sideW, yL + HOLE_H * 0.5f, pz, sideW, HOLE_H * 0.5f, hh, 0.0f, 2.0f);
					}
				}
			}
	}

	for (int r = 0; r < NUM_RAMPS; r++) {                      /* ramps: tilted planks */
		const RampDef *rp = &k_ramps[r];
		float run = 3.0f * CELL, rise = LVL_H;
		float ang = atanf(rise / run) * (rp->dz < 0 ? 1.0f : -1.0f);
		float cs = cosf(ang), sn = sinf(ang);
		float hy = 0.25f, hz = 0.5f * sqrtf(run * run + rise * rise);
		float z0 = cell_z((float)rp->czA) - (float)rp->dz * CELL * 0.5f;
		float zm = z0 + (float)rp->dz * run * 0.5f;
		V3 n = v3(0.0f, cs, sn);
		V3 mid = v3(cell_x((float)rp->cx), lvl_y(rp->lvl) + rise * 0.5f, zm);
		V3 c = v3sub(mid, v3mul(n, hy));
		add_solid(T_CONC, -1, -1, c.x, c.y, c.z, CELL * 0.5f, hy, hz, ang, 2.0f);
	}
	build_grid(0);
	g_buildZone = 1;                                            /* now the hangout */
	build_lobby();
	build_grid(1);
	g_buildZone = 2;                                            /* and the school */
	build_school();
	build_grid(2);
	g_buildZone = 3;                                            /* and the sandbox */
	build_sandbox();
	build_grid(3);
	g_buildZone = 0;
}

/* local -> world rotation about X (and its inverse), used by solids */
static inline V3 rotx(V3 p, float cs, float sn) { return v3(p.x, p.y * cs - p.z * sn, p.y * sn + p.z * cs); }
static inline V3 rotx_inv(V3 p, float cs, float sn) { return v3(p.x, p.y * cs + p.z * sn, -p.y * sn + p.z * cs); }

/* Sphere vs (possibly tilted) box. Returns true on overlap with the outward
 * push direction n and penetration depth pen. */
static bool sphere_vs_solid(const Solid *s, V3 p, float r, V3 *outN, float *outPen)
{
	V3 dc = v3sub(p, s->c);
	float rr = s->br + r;
	if (v3dot(dc, dc) > rr * rr) return false;           /* quick reject */
	V3 q = rotx_inv(dc, s->cs, s->sn);
	V3 cl = v3(clampf(q.x, -s->h.x, s->h.x), clampf(q.y, -s->h.y, s->h.y), clampf(q.z, -s->h.z, s->h.z));
	V3 d = v3sub(q, cl);
	float d2 = v3dot(d, d);
	V3 nl;
	float pen;
	if (d2 > r * r) return false;
	if (d2 > 1e-10f) {
		float dist = sqrtf(d2);
		nl = v3mul(d, 1.0f / dist);
		pen = r - dist;
	} else {                                   /* centre inside the box */
		float px = s->h.x - fabsf(q.x), py = s->h.y - fabsf(q.y), pz = s->h.z - fabsf(q.z);
		if (px <= py && px <= pz)  { nl = v3(signf(q.x), 0, 0); pen = px + r; }
		else if (py <= pz)         { nl = v3(0, signf(q.y), 0); pen = py + r; }
		else                       { nl = v3(0, 0, signf(q.z)); pen = pz + r; }
	}
	*outN = rotx(nl, s->cs, s->sn);
	*outPen = pen;
	return true;
}

/* Push a sphere out of all solids. Returns true if it touched anything. */
static bool resolve_sphere(V3 *p, float r, V3 *nOut)
{
	bool hit = false;
	float bestPen = 0.0f;
	V3 bestN = v3(0, 1, 0);
	for (int it = 0; it < 4; it++) {
		bool any = false;
		const short *lst; int ln = grid_list(*p, &lst);
		for (int li = 0; li < ln; li++) {
			V3 n; float pen;
			if (sphere_vs_solid(&g_solids[lst[li]], *p, r, &n, &pen)) {
				*p = v3add(*p, v3mul(n, pen));
				any = hit = true;
				if (pen > bestPen) { bestPen = pen; bestN = n; }
			}
		}
		if (!any) break;
	}
	if (hit && nOut) *nOut = bestN;
	return hit;
}

/* Is there clear air all along the straight line a -> b?  (3D, solid based) */
static bool los(V3 a, V3 b)
{
	V3 d = v3sub(b, a);
	int n = (int)(v3len(d) / 0.25f) + 1;
	for (int i = 1; i < n; i++) {
		V3 p = v3add(a, v3mul(d, (float)i / (float)n)), nn;
		float pen;
		const short *lst; int ln = grid_list(p, &lst);
		for (int k = 0; k < ln; k++)
			if (sphere_vs_solid(&g_solids[lst[k]], p, 0.04f, &nn, &pen)) return false;
	}
	return true;
}

/* Highest top surface directly below p (used for drop shadows). */
static bool ground_below(V3 p, float *outY, V3 *outN)
{
	bool found = false;
	float bestY = -1e9f;
	V3 bestN = v3(0, 1, 0);
	const short *lst; int ln = grid_list(p, &lst);
	for (int li = 0; li < ln; li++) {
		const Solid *s = &g_solids[lst[li]];
		if (s->cs < 0.3f) continue;
		V3 q0 = rotx_inv(v3sub(p, s->c), s->cs, s->sn);
		float t = (q0.y - s->h.y) / s->cs;            /* distance down to the top plane */
		if (t < -0.05f) continue;                      /* plane is above us */
		float qz = q0.z + t * s->sn;
		if (fabsf(q0.x) > s->h.x || fabsf(qz) > s->h.z) continue;
		float y = p.y - t;
		if (y > bestY) { bestY = y; bestN = rotx(v3(0, 1, 0), s->cs, s->sn); found = true; }
	}
	if (found) { *outY = bestY; *outN = bestN; }
	return found;
}

/* ---------------------------------------------------------------------------
 *  Navigation graph for the bots: one node per walkable cell per storey.
 *  Ramp cells only connect along the ramp, the ramp top links to the next storey.
 * ------------------------------------------------------------------------- */
static short g_adj[NNODE][5];
static unsigned char g_nadj[NNODE];
static float g_nodeY[NNODE];
static bool  g_nodeOK[NNODE], g_nodeRamp[NNODE], g_nodeReach[NNODE];

static int  node_id(int L, int cx, int cz) { return L * NCELL + cz * MAP_W + cx; }
static V3   node_pos(int n)
{
	int c = n % NCELL;
	return v3(cell_x((float)(c % MAP_W)), g_nodeY[n], cell_z((float)(c / MAP_W)));
}

static void add_edge(int a, int b)
{
	if (a < 0 || b < 0 || a >= NNODE || b >= NNODE || !g_nodeOK[a] || !g_nodeOK[b]) return;
	for (int i = 0; i < g_nadj[a]; i++) if (g_adj[a][i] == b) return;
	if (g_nadj[a] < 5 && g_nadj[b] < 5) {
		g_adj[a][g_nadj[a]++] = (short)b;
		g_adj[b][g_nadj[b]++] = (short)a;
	}
}

static void bfs(int from, int *dist)
{
	static int q[NNODE];
	for (int i = 0; i < NNODE; i++) dist[i] = 9999;
	int qh = 0, qt = 0;
	dist[from] = 0; q[qt++] = from;
	while (qh < qt) {
		int c = q[qh++];
		for (int k = 0; k < g_nadj[c]; k++) {
			int n = g_adj[c][k];
			if (dist[n] > dist[c] + 1) { dist[n] = dist[c] + 1; q[qt++] = n; }
		}
	}
}

static int step_down(int from, const int *dist)
{
	int best = from;
	for (int k = 0; k < g_nadj[from]; k++) {
		int n = g_adj[from][k];
		if (dist[n] < dist[best]) best = n;
	}
	return best;
}

static void build_nav(void)
{
	memset(g_nadj, 0, sizeof(g_nadj));
	memset(g_nodeRamp, 0, sizeof(g_nodeRamp));
	for (int L = 0; L < NUM_LVL; L++)
		for (int cz = 0; cz < MAP_H; cz++)
			for (int cx = 0; cx < MAP_W; cx++) {
				int n = node_id(L, cx, cz);
				char ch = map_ch(L, cx, cz);
				g_nodeOK[n] = (ch == '.' || ch == 'p');
				g_nodeY[n] = lvl_y(L);
			}
	for (int r = 0; r < NUM_RAMPS; r++)
		for (int i = 0; i < 3; i++) {
			const RampDef *rp = &k_ramps[r];
			int n = node_id(rp->lvl, rp->cx, rp->czA + i * rp->dz);
			g_nodeRamp[n] = true;
			g_nodeY[n] = lvl_y(rp->lvl) + ((float)i + 0.5f) / 3.0f * LVL_H;
		}
	for (int L = 0; L < NUM_LVL; L++)
		for (int cz = 0; cz < MAP_H; cz++)
			for (int cx = 0; cx < MAP_W; cx++) {
				int a = node_id(L, cx, cz);
				if (!g_nodeOK[a] || g_nodeRamp[a]) continue;
				if (cx + 1 < MAP_W) { int b = node_id(L, cx + 1, cz); if (!g_nodeRamp[b]) add_edge(a, b); }
				if (cz + 1 < MAP_H) { int b = node_id(L, cx, cz + 1); if (!g_nodeRamp[b]) add_edge(a, b); }
			}
	for (int r = 0; r < NUM_RAMPS; r++) {
		const RampDef *rp = &k_ramps[r];
		int cell[3];
		for (int i = 0; i < 3; i++) cell[i] = node_id(rp->lvl, rp->cx, rp->czA + i * rp->dz);
		add_edge(node_id(rp->lvl, rp->cx, rp->czA - rp->dz), cell[0]);
		add_edge(cell[0], cell[1]);
		add_edge(cell[1], cell[2]);
		add_edge(cell[2], node_id(rp->lvl + 1, rp->cx, rp->czA + 3 * rp->dz));
	}
	static int dist[NNODE];
	int start = node_id(0, 5, 5);
	bfs(start, dist);
	for (int n = 0; n < NNODE; n++) g_nodeReach[n] = g_nodeOK[n] && dist[n] < 9999;
}

/* the walkable node a position belongs to (nearest by floor height in its cell) */
static int node_of(V3 p)
{
	int cx = clampi((int)floorf(p.x / CELL + (float)MAP_W * 0.5f), 0, MAP_W - 1);
	int cz = clampi((int)floorf(p.z / CELL + (float)MAP_H * 0.5f), 0, MAP_H - 1);
	float feet = p.y - 0.65f;
	for (int ring = 0; ring < 3; ring++) {
		int best = -1;
		float bd = 1e9f;
		for (int dz = -ring; dz <= ring; dz++)
			for (int dx = -ring; dx <= ring; dx++) {
				if (ring > 0 && abs(dx) != ring && abs(dz) != ring) continue;
				int x = cx + dx, z = cz + dz;
				if (x < 0 || z < 0 || x >= MAP_W || z >= MAP_H) continue;
				for (int L = 0; L < NUM_LVL; L++) {
					int n = node_id(L, x, z);
					if (!g_nodeReach[n]) continue;
					float dy = feet - g_nodeY[n];
					float d = (float)(dx * dx + dz * dz) * 9.0f + dy * dy;
					if (d < bd) { bd = d; best = n; }
				}
			}
		if (best >= 0) return best;
	}
	return node_id(0, 5, 5);
}

static int random_node(void)       /* walkable, reachable, not on a ramp */
{
	for (int t = 0; t < 600; t++) {
		int n = rand() % NNODE;
		if (g_nodeReach[n] && !g_nodeRamp[n]) return n;
	}
	return node_id(0, 5, 5);
}

/* ---------------------------------------------------------------------------
 *  Geometry -> one vertex buffer in linear memory (static part + two dynamic
 *  parts that are rewritten every frame: top-screen HUD and bottom-screen UI)
 * ------------------------------------------------------------------------- */
typedef struct { float x, y, z, u, v, r, g, b, a; } Vertex;

/* your own full models: tools/model2h.py cuts models/player.glb, monster1.glb and monster2.glb into parts and makes this file
 * on GitHub.  With it, no part of the original gorilla is drawn. */
#if defined(__has_include)
#  if __has_include("models_gen.h")
#    include "models_gen.h"
#  endif
#endif
#ifndef MDL_ON
#  define MDL_ON 0
#endif
#if !MDL_ON
#  define MDL_VERTS 1
#  define MDL_HAS1 0
#  define MDL_HAS2 0
#  define MDL_LEVELS 1
static const int   k_mdlFirst[2][3][9], k_mdlCount[2][3][9], k_mdlFur[2][3][9];
static const float k_mdlC[3][9][3], k_mdlSh[3][2][3], k_mdlArm[3][2][2], k_mdlHeadH[3], k_mdlTop[3], k_mdlFront[3];
static const float k_mdlJoint[3][2][2][5];
static const Vertex k_mdlVerts[1];
#endif
enum { MP_HEAD, MP_CHEST, MP_BELLY, MP_UP0, MP_FORE0, MP_HAND0, MP_UP1, MP_FORE1, MP_HAND1 };
static int g_mdlStart;

#define MAX_STATIC_VERTS 30000
#define HUD_VERTS        6400
#define NAME_VERTS       1100        /* floating player names (world space, rewritten every frame) */
#define UI_VERTS         4600
static Vertex g_cpuVerts[MAX_STATIC_VERTS];
static int    g_nVerts;
static Vertex *g_vbo;
static int    g_texStart[4][NUM_TEX], g_texCount[4][NUM_TEX];     /* per place: backrooms / hangout / school */
static int    g_signStart[4], g_signCount[4];
static int    g_cubeStart, g_quadStart, g_ringStart;
static int    g_faceStart, g_faceCount;               /* the face patch drawn on the front of every head */
static int    g_sphereStart[3], g_sphereCount[3];     /* 3 levels of detail: smooth, medium, rough */
static int    g_hudStart, g_uiStart, g_nameStart, g_nameN;

static float shade_for_normal(V3 n)
{
	V3 l = v3norm(v3(0.35f, 0.85f, 0.40f));
	float d = v3dot(n, l);
	return 0.80f + 0.20f * (d > 0.0f ? d : 0.0f);      /* flat, office-style lighting */
}

static void push_quad(const Vertex q[4])
{
	static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
	if (g_nVerts + 6 > MAX_STATIC_VERTS) return;
	for (int i = 0; i < 6; i++) g_cpuVerts[g_nVerts++] = q[idx[i]];
}

static int face_tex(const Solid *s, int a, int sg)
{
	if (a == 1) {
		int t = (sg > 0) ? s->tTop : s->tBot;
		if (t >= 0) return t;
	}
	return s->tex;
}

/* One box.  UVs follow world metres so patterns stay a constant size.  When a
 * solid is given only the faces that use texture onlyTex are written. */
static void emit_box(V3 c, V3 hv, float cs, float sn, float tile, bool worldUV, const Solid *sol, int onlyTex)
{
	float h[3] = { hv.x, hv.y, hv.z };
	float cen[3] = { c.x, c.y, c.z };
	for (int a = 0; a < 3; a++) {
		for (int sg = -1; sg <= 1; sg += 2) {
			if (sol && face_tex(sol, a, sg) != onlyTex) continue;
			int t1 = (a + 1) % 3, t2 = (a + 2) % 3;
			float nl[3] = { 0, 0, 0 };
			nl[a] = (float)sg;
			float shade = shade_for_normal(rotx(v3(nl[0], nl[1], nl[2]), cs, sn));
			int ua, va;
			if (a == 0) { ua = 2; va = 1; } else if (a == 1) { ua = 0; va = 2; } else { ua = 0; va = 1; }
			Vertex q[4];
			for (int k = 0; k < 4; k++) {
				float lc[3];
				float s1 = (k == 1 || k == 2) ? 1.0f : -1.0f;
				float s2 = (k >= 2) ? 1.0f : -1.0f;
				lc[a] = (float)sg * h[a]; lc[t1] = s1 * h[t1]; lc[t2] = s2 * h[t2];
				V3 w = v3add(c, rotx(v3(lc[0], lc[1], lc[2]), cs, sn));
				q[k].x = w.x; q[k].y = w.y; q[k].z = w.z;
				if (worldUV) {
					q[k].u = (lc[ua] + cen[ua]) / tile;
					q[k].v = (lc[va] + cen[va]) / tile;
				} else {
					q[k].u = (s1 > 0) ? 1.0f : 0.0f;
					q[k].v = (s2 > 0) ? 1.0f : 0.0f;
				}
				q[k].r = q[k].g = q[k].b = shade;
				q[k].a = 1.0f;
			}
			push_quad(q);
		}
	}
}

static Vertex mkv(float x, float y, float z, float u, float v, float a)
{
	Vertex r = { x, y, z, u, v, 1.0f, 1.0f, 1.0f, a };
	return r;
}

/* Unit sphere (diameter 1, centred): round hands, joints, bodies */
static void emit_sphere(int SEG, int RINGS)
{
	for (int i = 0; i < RINGS; i++) {
		float t0 = PI_F * (float)i / (float)RINGS, t1 = PI_F * (float)(i + 1) / (float)RINGS;
		for (int j = 0; j < SEG; j++) {
			float p0 = 2.0f * PI_F * (float)j / (float)SEG, p1 = 2.0f * PI_F * (float)(j + 1) / (float)SEG;
			float th[4] = { t0, t0, t1, t1 }, ph[4] = { p0, p1, p1, p0 };
			Vertex q[4];
			for (int k = 0; k < 4; k++) {
				V3 n = v3(sinf(th[k]) * cosf(ph[k]), cosf(th[k]), sinf(th[k]) * sinf(ph[k]));
				float sh = shade_for_normal(n);
				q[k].x = 0.5f * n.x; q[k].y = 0.5f * n.y; q[k].z = 0.5f * n.z;
				q[k].u = 2.0f * ph[k] / (2.0f * PI_F);
				q[k].v = th[k] / PI_F;
				q[k].r = q[k].g = q[k].b = sh;
				q[k].a = 1.0f;
			}
			push_quad(q);
		}
	}
}

/* One corner of the face patch.  tj = 0..1 across (as the viewer sees it), ti = 0..1 from the top.
 * The patch hugs the front (+Z) of the unit sphere, and a smooth hill in the lower middle makes the muzzle stick out. */
#define FACE_AZ   0.87f      /* half width of the patch (radians)            */
#define FACE_EL0  (-0.95f)   /* bottom edge (radians, below the equator)     */
#define FACE_EL1  0.66f      /* top edge                                     */
static Vertex face_vertex(float tj, float ti)
{
	float az = FACE_AZ * (1.0f - 2.0f * tj);                 /* +az = the actor's right */
	float el = FACE_EL1 - ti * (FACE_EL1 - FACE_EL0);
	V3 d = v3(sinf(az) * cosf(el), sinf(el), cosf(az) * cosf(el));
	float hx = az / 0.42f, hy = (el + 0.30f) / 0.30f;
	float s = 1.025f + 0.26f * expf(-(hx * hx + hy * hy));   /* head surface + muzzle bump */
	float sh = shade_for_normal(d);
	Vertex v = { 0.5f * s * d.x, 0.5f * s * d.y, 0.5f * s * d.z, tj, 1.0f - ti, sh, sh, sh, 1.0f };
	return v;
}

/* one word of a wall sign, written with the pixel font as little quads */
static void emit_sign(const SignDef *sg)
{
	int n = (int)strlen(sg->text);
	float cw = sg->h * 0.75f;                                  /* a font cell is 6 wide x 8 tall */
	float total = (float)n * cw;
	for (int i = 0; i < n; i++) {
		int cell = font_cell(sg->text[i]);
		if (cell == 1) continue;
		float u0 = (float)((cell % 8) * 8) / 64.0f, u1 = (float)((cell % 8) * 8 + 6) / 64.0f;
		float vt = 1.0f - (float)((cell / 8) * 8) / 64.0f, vb = 1.0f - (float)((cell / 8) * 8 + 8) / 64.0f;   /* textures are upside-down on the GPU */
		V3 l = v3add(sg->c, v3mul(sg->right, -0.5f * total + (float)i * cw));
		V3 r = v3add(l, v3mul(sg->right, cw));
		float yt = sg->c.y + 0.5f * sg->h, yb = sg->c.y - 0.5f * sg->h;
		Vertex q[4] = {
			{ l.x, yt, l.z, u0, vt, sg->r, sg->g, sg->b, 1.0f }, { r.x, yt, r.z, u1, vt, sg->r, sg->g, sg->b, 1.0f },
			{ r.x, yb, r.z, u1, vb, sg->r, sg->g, sg->b, 1.0f }, { l.x, yb, l.z, u0, vb, sg->r, sg->g, sg->b, 1.0f }
		};
		push_quad(q);
	}
}

static bool build_geometry(void)
{
	g_nVerts = 0;
	for (int z = 0; z < 4; z++) {
		for (int t = 0; t < NUM_TEX; t++) {
			g_texStart[z][t] = g_nVerts;
			for (int i = 0; i < g_nSolids; i++) {
				const Solid *s = &g_solids[i];
				if (s->zone != z) continue;
				emit_box(s->c, s->h, s->cs, s->sn, s->tile, true, s, t);
			}
			g_texCount[z][t] = g_nVerts - g_texStart[z][t];
		}
		g_signStart[z] = g_nVerts;
		for (int i = 0; i < g_nSigns; i++) if (g_signs[i].zone == z) emit_sign(&g_signs[i]);
		g_signCount[z] = g_nVerts - g_signStart[z];
	}
	/* unit cube (side 1, centred) used for the arm segments */
	g_cubeStart = g_nVerts;
	emit_box(v3(0, 0, 0), v3(0.5f, 0.5f, 0.5f), 1.0f, 0.0f, 1.0f, false, NULL, 0);

	{
		static const int segs[3] = { 12, 8, 6 }, rings[3] = { 8, 6, 4 };   /* 576 / 288 / 144 vertices */
		for (int l = 0; l < 3; l++) {
			g_sphereStart[l] = g_nVerts;
			emit_sphere(segs[l], rings[l]);
			g_sphereCount[l] = g_nVerts - g_sphereStart[l];
		}
	}

	/* unit quad lying in the XZ plane (drop shadows) */
	g_quadStart = g_nVerts;
	{
		Vertex q[4] = { mkv(-0.5f, 0, -0.5f, 0, 0, 1), mkv(0.5f, 0, -0.5f, 1, 0, 1),
		                mkv(0.5f, 0, 0.5f, 1, 1, 1),   mkv(-0.5f, 0, 0.5f, 0, 1, 1) };
		push_quad(q);
	}

	/* face patch: 8 x 6 little quads curved over the front of the head */
	g_faceStart = g_nVerts;
	for (int i = 0; i < 6; i++)
		for (int j = 0; j < 8; j++) {
			float j0 = (float)j / 8.0f, j1 = (float)(j + 1) / 8.0f, i0 = (float)i / 6.0f, i1 = (float)(i + 1) / 6.0f;
			Vertex q[4] = { face_vertex(j0, i0), face_vertex(j1, i0), face_vertex(j1, i1), face_vertex(j0, i1) };
			push_quad(q);
		}
	g_faceCount = g_nVerts - g_faceStart;

	/* screen-edge ring for the vignette: alpha 1 at the outer edge, 0 inside */
	g_ringStart = g_nVerts;
	{
		const float ox = 1.02f, oy = 1.02f, ix = 0.86f, iy = 0.80f;
		float O[4][2] = { { -ox, -oy }, { ox, -oy }, { ox, oy }, { -ox, oy } };
		float I[4][2] = { { -ix, -iy }, { ix, -iy }, { ix, iy }, { -ix, iy } };
		for (int i = 0; i < 4; i++) {
			int j = (i + 1) & 3;
			Vertex q[4] = { mkv(O[i][0], O[i][1], 0, 0, 0, 1), mkv(O[j][0], O[j][1], 0, 1, 0, 1),
			                mkv(I[j][0], I[j][1], 0, 1, 1, 0), mkv(I[i][0], I[i][1], 0, 0, 1, 0) };
			push_quad(q);
		}
	}
	if (g_nVerts >= MAX_STATIC_VERTS) return false;

	g_hudStart = g_nVerts;
	g_uiStart  = g_hudStart + HUD_VERTS;
	g_nameStart = g_uiStart + UI_VERTS;
	g_mdlStart = g_nameStart + NAME_VERTS;
	size_t total = (size_t)(g_mdlStart + MDL_VERTS);
	g_vbo = (Vertex *)linearAlloc(sizeof(Vertex) * total);
	if (!g_vbo) return false;
	memset(g_vbo, 0, sizeof(Vertex) * total);
	memcpy(g_vbo, g_cpuVerts, sizeof(Vertex) * (size_t)g_nVerts);
	memcpy(g_vbo + g_mdlStart, k_mdlVerts, sizeof(Vertex) * MDL_VERTS);
	GSPGPU_FlushDataCache(g_vbo, (u32)(sizeof(Vertex) * total));
	return true;
}

/* ---------------------------------------------------------------------------
 *  Actors: the player (index 0) and the bots (1..5) share one body.  Each has
 *  two arms driven by a GameInput - for you it comes from the controls, for a
 *  bot from a small virtual controller (see bot_think).  Same physics for all.
 * ------------------------------------------------------------------------- */
typedef struct {
	V3    L;            /* arm "controller" position, relative to shoulder, yaw frame */
	V3    vrel;         /* arm velocity relative to the body, world axes              */
	V3    H;            /* real hand position (world), stopped by geometry             */
	V3    anchor;       /* world position locked while grabbing a surface              */
	V3    launch;       /* smoothed push/pull velocity, used for take-off              */
	V3    n;            /* last contact normal                                         */
	V3    Lv;           /* arm smoothing velocity (local)                              */
	V3    cmdHeld;      /* last accepted stick target (noise gate)                     */
	V3    perp;         /* smoothed elbow bend direction                               */
	V3    elbow;        /* elbow position (computed once per frame)                    */
	int   held;         /* monster: actor held by this hand (-1 none)                  */
	int   part;         /* what part of that actor this hand holds: PART_BODY / PART_HEAD / PART_ARML / PART_ARMR */
	float y;            /* vertical axis -1..1                                         */
	bool  contact;      /* hand overlaps a surface                                     */
	bool  wasContact;
	bool  pushing;      /* ... and is moving into / along it                           */
	bool  grabbed;      /* locked onto a surface                                       */
	bool  engaged, wasEngaged;   /* pushing || grabbed                                 */
} Hand;

typedef struct {
	float sx[2], sz[2]; /* per hand: X (right +) and Z (forward +), -1..1 */
	int   ydir[2];      /* per hand: +1 raise, -1 lower, 0 neutral        */
	float yset[2];      /* bots: absolute vertical target (when useY)     */
	bool  useY;
	bool  jump;         /* X was pressed: jump (only works while standing on something) */
	bool  grabA;        /* both hands grab                                 */
	bool  grabH[2];     /* that hand grabs                                 */
	bool  kin;          /* bots: body walks at (mx,mz) instead of pushing off hands */
	float mx, mz;       /* bots: wanted horizontal body velocity (m/s, world axes)  */
	bool  walker;       /* a walking player (stick / D-Pad): the same walking body the bots have, steered by wx / wz */
	float wx, wz;       /* wanted walk direction in the body's own frame (x right, z forward), length 0..1 */
} GameInput;

#define NUM_BOTS    5
#define NUM_ACTORS  (NUM_BOTS + 1)

typedef struct {
	V3    pos, vel;               /* body centre                                 */
	float yaw, pitch;             /* radians                                     */
	Hand  hand[2];
	float reach, aspeed;          /* arm length / arm speed multipliers          */
	bool  alive, monster, injured, ground;   /* ground: touching a floor-like surface this frame */
	int   skin;
	int   mform;                  /* monster form: 0 normal, 1 = the Gilla Pass VOID GORILLA (looks only) */
	int   hat, face;              /* cosmetics worn (0 = none)                  */
	float talk;                   /* how loud they are talking right now: 0 quiet .. 1 yelling */
	int   holder;                 /* monster actor holding me, or -1             */
	float tear, tearBase;         /* rip progress 0..1, closest hand spacing seen */
	float stretch;                /* body stretch while it is pulled apart between two hands (1 = normal) */
	V3    throwVel;               /* smoothed velocity while being held = what a throw launches with */
	float heldFor;                /* seconds I have been held                    */
	float fly;                    /* >0: I was thrown and fly like a ball (seconds left) */
	float gore;                   /* >0: my hands are covered in blood (seconds left) */
	bool  armOff[2];              /* an arm that was ripped off: [0] = left, [1] = right (it can never be used again) */
	float armGrace[2];            /* online: ignore "the arm is back" news from the network for this long (s) */
	float bleed;                  /* >0: the stumps of ripped-off arms still bleed (seconds left) */
	V3    hamPrev;                /* VOID GORILLA hammer: where its head was last step */
	bool  hamInit;
	float hamCool;                /* seconds before the hammer can smash again */
	float hamFx;                  /* seconds before the hammer makes another impact sound */
	float hamBlood;               /* >0: the hammer is covered in blood (seconds left) */
	float dmg;                    /* hammer damage 0..2: the face gets mushed more and more, 2 = dead */
	int   ripPlan, ripArm;        /* bot monster: what it wants to tear off (0 in half, 1 head, 2 an arm) and which arm */
	/* bot brain */
	float stun, think, phase, holdT, stuckT, goalAge, nudge, cool, jumpT;
	int   stuckN, sightT, lastGoal;
	bool  sees, selfPick;
	V3    stuckPos;
	int   goal, target;
	float climb;                  /* smoothed slope under the bot (rise per metre) */
	int   dist[NNODE];            /* BFS distance field toward its goal          */
} Actor;

static Actor g_act[NUM_ACTORS];
static M4    g_proj;

/* effects / messages */
static float g_time = 0.0f;
static float g_slap = 0.0f;                /* 1 -> 0, hard-slap vignette    */
static float g_hurt = 0.0f;                /* 1 -> 0, being torn apart      */
static float g_splat = 0.0f;              /* 1 -> 0, blood sprayed on the camera (somebody was ripped close to you) */
static float g_shake = 0.0f;               /* camera shake                  */
static float g_fovCur = 75.0f;
static int   g_quality = 0;                /* 0 = full detail .. 2 = lightest.  Drops by itself when the frame rate is low. */
static int   g_slowFrames = 0;             /* counts missed 60 Hz frames (drives g_quality)  */
static float g_fps = 60.0f;                /* smoothed frame rate shown on the HUD           */
static char  g_msg[40] = "";
static int   g_msgTimer = 0;

static void set_msg(const char *s, int frames)
{
	snprintf(g_msg, sizeof(g_msg), "%s", s);
	g_msgTimer = frames;
}

/* ---------------------------------------------------------------------------
 *  COINS + COSMETICS.  Coins are earned by winning rounds and by ripping people apart, and spent in the hangout shop.
 *  What you own and wear is saved in its own small file on the SD card.
 * ------------------------------------------------------------------------- */
#define COINS_ROUND_WIN   10         /* coins for every round you win (runner or monster)  */
#define COINS_KILL        10         /* coins for every person you rip apart as the monster */
#define WALLET_PATH       "sdmc:/gt3ds_wallet.bin"
#define WAL_MAGIC         0x4C415747u
#define WAL_WORDS         7          /* magic, version, coins, owned, hat, face, check */

enum { CS_HAT, CS_FACE, CS_SLOTS };
#define COS_SHOP_N   5                   /* items per slot you can buy in the shop                         */
#define COS_PER_SLOT 8                   /* ... plus 3 per slot that only the Gilla Pass gives (index 6..8) */
#define NUM_COS      16

typedef struct { const char *name; int price; const char *desc; } CosDef;
/* id = slot * 5 + (index - 1) for the shop items, 10 + slot * 3 + (index - 6) for the pass items.  A worn index of 0 means nothing. */
static const CosDef k_cos[NUM_COS] = {
	{ "TOP HAT",      60,  "A FANCY BLACK TOP HAT" },
	{ "PARTY HAT",    30,  "STRIPY PARTY CONE WITH A POM" },
	{ "CROWN",        150, "A SHINY GOLD CROWN" },
	{ "BEANIE",       40,  "A COSY RED WOOLLY BEANIE" },
	{ "COWBOY HAT",   80,  "YEEHAW" },
	{ "SUNGLASSES",   40,  "TOO COOL FOR THE BACKROOMS" },
	{ "PINK SHADES",  60,  "ROSE TINTED GLASSES" },
	{ "CLOWN NOSE",   30,  "HONK HONK" },
	{ "MUSTACHE",     45,  "A VERY DISTINGUISHED MUSTACHE" },
	{ "EYE PATCH",    50,  "ARRR" },
	/* Gilla Pass rewards (ids 10..15: hats 6..8, then face items 6..8). Price 0 = not for sale. */
	{ "HALO",         0,   "A FLOATING GOLD HALO" },
	{ "DEVIL HORNS",  0,   "TWO RED HORNS" },
	{ "WIZARD HAT",   0,   "POINTY, PURPLE, MAGIC" },
	{ "LASER SHADES", 0,   "GLOWING RED LENSES" },
	{ "GOLD MONOCLE", 0,   "VERY FANCY" },
	{ "BATTLE SCAR",  0,   "YOU SHOULD SEE THE OTHER GUY" }
};
static const char *k_cosTab[CS_SLOTS] = { "HATS", "FACE" };

static struct { u32 coins, owned; int hat, face; } g_wal;
static bool  g_walDirty = false;
static int   g_walDelay = 0;
static float g_coinPop = 0.0f;       /* "+10 COINS" flash on the HUD */
static int   g_coinPopN = 0;

static bool g_shopOpen = false;      /* the shop screen is open (hangout only) */
static int  g_shopTab = 0, g_shopSel = 0;     /* selected tab, selected row (0 = take it off, 1..5 = items) */
static char g_shopMsg[40] = "";
static int  g_shopMsgT = 0;
static bool g_mirror = false;        /* the camera looks at your own gorilla (shop): draw yourself like everybody else */

static bool cos_owned(int id) { return id >= 0 && id < NUM_COS && ((g_wal.owned >> id) & 1u) != 0; }
static int  cos_id(int slot, int idx) { return idx <= COS_SHOP_N ? slot * COS_SHOP_N + idx - 1 : 10 + slot * 3 + (idx - COS_SHOP_N - 1); }
static int *wal_slot(int slot) { return slot == CS_HAT ? &g_wal.hat : &g_wal.face; }

static void wallet_add(int n)
{
	if (n <= 0) return;
	u32 c = g_wal.coins + (u32)n;
	g_wal.coins = c > 999999u ? 999999u : c;
	g_walDirty = true;
	g_walDelay = 30;
	g_coinPopN = (g_coinPop > 0.0f) ? g_coinPopN + n : n;
	g_coinPop = 3.0f;
}

static void wallet_save(void)
{
	u32 s[WAL_WORDS];
	memset(s, 0, sizeof(s));
	s[0] = WAL_MAGIC;
	s[1] = 1u;
	s[2] = g_wal.coins;
	s[3] = g_wal.owned;
	s[4] = (u32)g_wal.hat;
	s[5] = (u32)g_wal.face;
	s[WAL_WORDS - 1] = save_check(s, WAL_WORDS - 1);
	g_walDirty = false;
	FILE *f = fopen(WALLET_PATH, "wb");
	if (!f) return;
	fwrite(s, sizeof(s), 1, f);
	fclose(f);
}

static void wallet_load(void)
{
	memset(&g_wal, 0, sizeof(g_wal));
	FILE *f = fopen(WALLET_PATH, "rb");
	if (!f) return;
	u32 s[WAL_WORDS];
	memset(s, 0, sizeof(s));
	size_t n = fread(s, 1, sizeof(s), f);
	fclose(f);
	if (n != sizeof(s) || s[0] != WAL_MAGIC || s[1] != 1u || s[WAL_WORDS - 1] != save_check(s, WAL_WORDS - 1)) return;
	g_wal.coins = s[2] > 999999u ? 999999u : s[2];
	g_wal.owned = s[3] & ((1u << NUM_COS) - 1u);
	g_wal.hat = (int)s[4];
	g_wal.face = (int)s[5];
	if (g_wal.hat < 0 || g_wal.hat > COS_PER_SLOT || (g_wal.hat && !cos_owned(cos_id(CS_HAT, g_wal.hat)))) g_wal.hat = 0;
	if (g_wal.face < 0 || g_wal.face > COS_PER_SLOT || (g_wal.face && !cos_owned(cos_id(CS_FACE, g_wal.face)))) g_wal.face = 0;
}

/* standing on the mat in front of the shop counter (hangout, online) */
static bool shop_in_zone(void)
{
	if (!(g_online && g_zone == 1 && g_scene == SC_GAME)) return false;
	const Actor *me = &g_act[0];
	return me->alive && me->pos.x > 5.8f && me->pos.x < 8.5f && fabsf(me->pos.z) < 3.6f && me->pos.y < 2.5f;
}

static void shop_say(const char *s)
{
	snprintf(g_shopMsg, sizeof(g_shopMsg), "%s", s);
	g_shopMsgT = 100;
}

static void shop_set_tab(int t)
{
	g_shopTab = t;
	g_shopSel = *wal_slot(t);          /* start on what you wear now */
}

static void shop_open(void)
{
	grab_clear();
	g_shopOpen = true;
	g_shopMsgT = 0;
	shop_set_tab(CS_HAT);
}

static void shop_act(void)             /* A / second tap on a row: buy it, wear it or take it off */
{
	int *worn = wal_slot(g_shopTab);
	if (g_shopSel == 0) {
		*worn = 0;
		shop_say("TOOK IT OFF");
	} else {
		int id = cos_id(g_shopTab, g_shopSel);
		if (cos_owned(id)) {
			if (*worn == g_shopSel) { *worn = 0; shop_say("TOOK IT OFF"); }
			else { *worn = g_shopSel; shop_say("NOW WEARING IT"); }
		} else if (k_cos[id].price <= 0) {
			shop_say("UNLOCK IT IN THE GILLA PASS");
		} else if (g_wal.coins >= (u32)k_cos[id].price) {
			g_wal.coins -= (u32)k_cos[id].price;
			g_wal.owned |= 1u << id;
			*worn = g_shopSel;
			shop_say("BOUGHT IT! NOW WEARING IT");
		} else {
			shop_say("NOT ENOUGH COINS");
		}
	}
	g_walDirty = true;
	g_walDelay = 30;
}


/* ---------------------------------------------------------------------------
 *  GILLA PASS.  Play to earn XP; every 150 XP unlocks the next of 15 tiers.  Each tier holds a reward you claim in the
 *  pass screen (pause menu > GILLA PASS): coins, pass-only hats and face items, and at tier 10 a new monster form,
 *  the VOID GORILLA.  Everything is saved on the SD card (sdmc:/gt3ds_pass.bin).
 *    XP:  every 30 s survived as a runner +15,  every kill +40,  every arm ripped off +15,  a round played +20,  a round won +60.
 * ------------------------------------------------------------------------- */
#define PASS_PATH       "sdmc:/gt3ds_pass.bin"
#define PASS_MAGIC      0x53504C47u
#define PASS_WORDS      6              /* magic, version, xp, claimed, form on, check */
#define PASS_TIERS      15
#define XP_PER_TIER     150
#define XP_SURVIVE_T    30.0f
#define XP_SURVIVE      15
#define XP_KILL         40
#define XP_ARM          15
#define XP_ROUND        20
#define XP_WIN          60

enum { PR_COINS, PR_HAT, PR_FACE, PR_FORM };
typedef struct { int type, val; } PassReward;
static const PassReward k_passRw[PASS_TIERS] = {
	{ PR_COINS, 20 }, { PR_HAT, 6 },  { PR_COINS, 30 }, { PR_FACE, 6 }, { PR_COINS, 50 },
	{ PR_HAT, 7 },    { PR_COINS, 40 }, { PR_FACE, 7 }, { PR_COINS, 75 }, { PR_FORM, 1 },
	{ PR_COINS, 60 }, { PR_HAT, 8 },    { PR_COINS, 80 }, { PR_FACE, 8 }, { PR_COINS, 200 }
};

static struct { u32 xp, claimed; int formOn; float surviveT; } g_pass;
static bool  g_passDirty = false;
static int   g_passDelay = 0;
static float g_xpPop = 0.0f, g_tierPop = 0.0f;       /* "+15 XP" / "TIER 3 UNLOCKED" flashes on the HUD */
static int   g_xpPopN = 0, g_tierPopN = 0;
static bool  g_passOpen = false;                      /* the pass screen is open (from the pause menu) */
static int   g_passSel = 0, g_passTop = 0;
static char  g_passMsg[48] = "";
static int   g_passMsgT = 0;

static int pass_level(void)           /* tiers unlocked so far (0..15) */
{
	u32 l = g_pass.xp / XP_PER_TIER;
	return l > PASS_TIERS ? PASS_TIERS : (int)l;
}

static bool pass_has_form(void)       /* has the monster-form tier been claimed? */
{
	for (int t = 0; t < PASS_TIERS; t++)
		if (k_passRw[t].type == PR_FORM) return ((g_pass.claimed >> t) & 1u) != 0;
	return false;
}

static int pass_claimable(void)       /* how many unlocked rewards are waiting */
{
	int n = 0, lv = pass_level();
	for (int t = 0; t < lv; t++) if (!((g_pass.claimed >> t) & 1u)) n++;
	return n;
}

static void pass_xp(int n)
{
	if (n <= 0) return;
	const u32 cap = (u32)(PASS_TIERS * XP_PER_TIER);
	if (g_pass.xp >= cap) return;
	int before = pass_level();
	u32 nx = g_pass.xp + (u32)n;
	if (nx > cap) nx = cap;
	int gain = (int)(nx - g_pass.xp);
	g_pass.xp = nx;
	g_xpPopN = (g_xpPop > 0.0f) ? g_xpPopN + gain : gain;
	g_xpPop = 3.0f;
	if (pass_level() > before) { g_tierPop = 4.0f; g_tierPopN = pass_level(); }
	g_passDirty = true;
	g_passDelay = 30;
}

static void pass_save(void)
{
	u32 s[PASS_WORDS];
	memset(s, 0, sizeof(s));
	s[0] = PASS_MAGIC;
	s[1] = 1u;
	s[2] = g_pass.xp;
	s[3] = g_pass.claimed;
	s[4] = (u32)g_pass.formOn;
	s[PASS_WORDS - 1] = save_check(s, PASS_WORDS - 1);
	g_passDirty = false;
	FILE *f = fopen(PASS_PATH, "wb");
	if (!f) return;
	fwrite(s, sizeof(s), 1, f);
	fclose(f);
}

static void pass_load(void)
{
	memset(&g_pass, 0, sizeof(g_pass));
	FILE *f = fopen(PASS_PATH, "rb");
	if (!f) return;
	u32 s[PASS_WORDS];
	memset(s, 0, sizeof(s));
	size_t n = fread(s, 1, sizeof(s), f);
	fclose(f);
	if (n != sizeof(s) || s[0] != PASS_MAGIC || s[1] != 1u || s[PASS_WORDS - 1] != save_check(s, PASS_WORDS - 1)) return;
	g_pass.xp = s[2] > (u32)(PASS_TIERS * XP_PER_TIER) ? (u32)(PASS_TIERS * XP_PER_TIER) : s[2];
	g_pass.claimed = s[3] & ((1u << PASS_TIERS) - 1u);
	g_pass.formOn = s[4] ? 1 : 0;
}

/* claim the reward of tier t (0-based).  1 = claimed, 0 = not unlocked yet, -1 = already claimed */
static int pass_claim(int t)
{
	if (t < 0 || t >= PASS_TIERS || pass_level() <= t) return 0;
	if ((g_pass.claimed >> t) & 1u) return -1;
	const PassReward *r = &k_passRw[t];
	if (r->type == PR_COINS) wallet_add(r->val);
	else if (r->type == PR_HAT || r->type == PR_FACE) {
		int slot = (r->type == PR_HAT) ? CS_HAT : CS_FACE;
		g_wal.owned |= 1u << cos_id(slot, r->val);
		if (*wal_slot(slot) == 0) *wal_slot(slot) = r->val;       /* wear it right away if that slot is empty */
		g_walDirty = true;
		g_walDelay = 30;
	} else if (r->type == PR_FORM) g_pass.formOn = 1;
	g_pass.claimed |= 1u << t;
	g_passDirty = true;
	g_passDelay = 30;
	return 1;
}

/* what your own gorilla wears: your choice, or (in the shop) the row you are looking at */
static void cos_self_apply(void)
{
	int hat = g_wal.hat, face = g_wal.face;
	if (g_shopOpen) { if (g_shopTab == CS_HAT) hat = g_shopSel; else face = g_shopSel; }
	g_act[0].hat = hat;
	g_act[0].face = face;
	g_act[0].mform = (g_pass.formOn && pass_has_form()) ? 1 : 0;
}

static V3 shoulder_pos(const Actor *a, int h)
{
	V3 local = v3(h == 0 ? -SHOULDER_X : SHOULDER_X, SHOULDER_Y, 0.0f);
	return v3add(a->pos, yaw_rot(local, a->yaw));
}

/* ---- rounds, monsters, torn-apart pieces ---- */
#define MONSTER_GRAB_R    1.25f     /* monster reach: hand to victim centre   */
#define RIP_PULL          1.00f     /* hands must spread this much to rip     */
#define RIP_MAX_SEP       1.85f     /* ... but never more than this spacing    */
#define INTERMISSION_T    8.0f
#define ROUND_T           75.0f
#define ROUND_END_T       5.0f
#define MAX_GIBS          64

/* throwing: let go of somebody you hold while swinging your arms and they fly off */
#define THROW_BOOST       1.45f     /* thrown speed = how fast they were moving x this */
#define THROW_MAX_SPEED   13.0f     /* fastest possible throw (m/s)                */
#define THROW_MIN_SPEED   2.0f      /* slower than this = they are just dropped    */
#define THROW_SMOOTH      0.5f      /* velocity smoothing per frame (0..1)         */
#define THROW_SETTLE_T    0.20f     /* ignore the grab "snap" for this long          */
#define THROW_FLY_T       2.5f      /* longest flight before they get control back */
#define THROW_BOUNCE      0.45f     /* how bouncy walls / floors are in flight     */
#define THROW_DAZE_T      0.6f      /* bot runners are dazed this long after landing */

typedef struct { V3 p, v, hv; float r, life, age, ang, spin, tone; int skin, form, shape, cHand; bool on, rest, carried; } Gib;   /* shape: 0 fur ball, 1 arm, 2 meat chunk, 3 bone, 4 organ */

enum { PH_INTERMISSION, PH_RUNNING, PH_END, PH_WAIT };   /* PH_WAIT: online lobby, waiting for 2+ players */
static Gib   g_gib[MAX_GIBS];

/* The two halves of a body that was torn apart: they stay in the monster's hands for a moment, then drop and tumble. */
#define MAX_HALVES   12
#define HALF_HOLD_T  0.9f
typedef struct {
	V3    p, v, up, hint, axis;     /* up = from the belly end toward the head end; hint = which way the face looks */
	float ang, spin, life, age, hold, r;
	int   form;
	int   skin, kind, holder, hand; /* kind 0 = head + chest, 1 = belly, 2 = a head, 3 = chest + belly with a torn neck */
	float bleed;                    /* seconds it still bleeds */
	bool  pooled, on, carried;      /* carried: the monster (you) holds this piece in a hand */
	int   cHand;
	V3    hv;                       /* smoothed hand velocity = what a throw launches with */
	int   hat, face, armsOff;       /* kind 2: its cosmetics; kind 3: which arms the body already lost (bit 0 left, bit 1 right) */
} Half;
static Half  g_half[MAX_HALVES];
/* per kind of half: how far along its "up" it sits from the monster's hand, where its cut is, and its collision radius */
static const float k_halfHold[4] = { -0.18f, 0.12f, 0.05f, -0.15f };
static const float k_halfCut[4]  = { -0.17f, 0.105f, -0.14f, 0.24f };
static const float k_halfR[4]    = { 0.30f, 0.22f, 0.16f, 0.28f };
static int   g_phase = PH_INTERMISSION, g_round = 0, g_monster = 0;    /* monster: 0 = you, 1..5 = bots */
static float g_phaseT = 0.0f, g_deadT = 0.0f;
static int   g_wins = 0, g_losses = 0, g_spawnNode = 0;
static int   g_catcher = -1;               /* who tore the player apart */
static int   g_dbgUnstick = 0;
static bool  g_partRound = true;           /* online: were you alive when this round began? */

static float frand01(void) { return (float)(rand() & 0x7fff) / 32767.0f; }

/* ---------------------------------------------------------------------------
 *  GORE: blood droplets that fly, and blood splats / pools that stay on the floor and walls for a while.
 * ------------------------------------------------------------------------- */
#define MAX_DROPS   48
#define MAX_DECALS  96
typedef struct { V3 p, v; float size, life; bool on; } Drop;
typedef struct { V3 p, n; float size, maxSize, grow, life, ang, asp; bool on; } Decal;
static Drop  g_drop[MAX_DROPS];
static Decal g_decal[MAX_DECALS];
static int   g_dropNext = 0, g_decalNext = 0;
static void sfx_play(int id, const V3 *pos, float vol, float pitch);     /* (the sound section is further down) */

static void gore_clear(void)
{
	memset(g_drop, 0, sizeof(g_drop));
	memset(g_decal, 0, sizeof(g_decal));
	g_dropNext = g_decalNext = 0;
}

static void spawn_decal(V3 p, V3 n, float size, float maxSize, float grow)
{
	Decal *d = &g_decal[g_decalNext];
	g_decalNext = (g_decalNext + 1) % MAX_DECALS;
	d->p = p;
	d->n = (v3len(n) > 0.1f) ? v3norm(n) : v3(0, 1, 0);
	d->size = size;
	d->maxSize = fmaxf(maxSize, size);
	d->grow = grow;
	d->life = 40.0f;
	d->ang = frand01() * 6.2832f;
	d->asp = 0.75f + 0.5f * frand01();
	d->on = true;
}

static void spawn_drop(V3 p, V3 v, float size)
{
	Drop *d = &g_drop[g_dropNext];
	g_dropNext = (g_dropNext + 1) % MAX_DROPS;
	d->p = p; d->v = v; d->size = size; d->life = 1.6f; d->on = true;
}

static void gore_update(void)
{
	for (int i = 0; i < MAX_DECALS; i++) {
		Decal *d = &g_decal[i];
		if (!d->on) continue;
		if (d->size < d->maxSize) d->size = fminf(d->maxSize, d->size + d->grow * DT);
	}
	for (int i = 0; i < MAX_DROPS; i++) {
		Drop *d = &g_drop[i];
		if (!d->on) continue;
		d->life -= DT;
		if (d->life <= 0.0f) { d->on = false; continue; }
		d->v.y -= GRAVITY * DT;
		d->p = v3add(d->p, v3mul(d->v, DT));
		const short *lst; int ln = grid_list(d->p, &lst);
		for (int k = 0; k < ln; k++) {
			V3 n; float pen;
			if (!sphere_vs_solid(&g_solids[lst[k]], d->p, 0.03f, &n, &pen)) continue;
			if (frand01() < 0.65f) spawn_decal(v3sub(d->p, v3mul(n, 0.03f)), n, 0.10f + d->size * 4.0f, 0.0f, 0.0f);
			d->on = false;
			break;
		}
	}
}

static int count_runners(void)
{
	int n = 0;
	for (int i = 0; i < NUM_ACTORS; i++) if (g_act[i].alive && !g_act[i].monster) n++;
	return n;
}

static int g_goreForm = 0;          /* model of the person being torn apart: 0 player, 1 monster1, 2 void gorilla */
static int mdl_char(const Actor *a) { return a->mform ? 2 : (a->monster ? 1 : 0); }   /* which model file somebody wears */

static void spawn_gib(V3 p, V3 v, float r, int skin, int shape)
{
	int slot = 0;
	for (int i = 0; i < MAX_GIBS; i++) {                 /* a free slot, else replace the oldest piece */
		if (!g_gib[i].on) { slot = i; break; }
		if (g_gib[i].age > g_gib[slot].age) slot = i;
	}
	Gib *g = &g_gib[slot];
	memset(g, 0, sizeof(*g));
	g->on = true; g->p = p; g->v = v; g->r = r; g->life = 9.0f;
	g->ang = frand01() * 6.28f; g->spin = (frand01() - 0.5f) * 12.0f;
	g->skin = skin; g->form = g_goreForm; g->shape = shape; g->tone = frand01();
}

/* rotate v around the unit axis k */
static V3 rot_axis(V3 v, V3 k, float ang)
{
	float c = cosf(ang), s = sinf(ang);
	return v3add(v3add(v3mul(v, c), v3mul(v3cross(k, v), s)), v3mul(k, v3dot(k, v) * (1.0f - c)));
}

static Half *spawn_half(V3 p, V3 up, V3 hint, int skin, int kind, int holder, int hand)
{
	int slot = 0;
	for (int i = 0; i < MAX_HALVES; i++) {
		if (!g_half[i].on) { slot = i; break; }
		if (g_half[i].age > g_half[slot].age) slot = i;
	}
	Half *h = &g_half[slot];
	memset(h, 0, sizeof(*h));
	V3 ax = v3(frand01() - 0.5f, 0.0f, frand01() - 0.5f);
	h->axis = (v3len(ax) > 0.05f) ? v3norm(ax) : v3(1, 0, 0);
	h->p = p; h->up = up; h->hint = hint;
	h->spin = (frand01() - 0.5f) * 5.0f;
	h->life = 14.0f; h->hold = HALF_HOLD_T;
	h->r = k_halfR[clampi(kind, 0, 3)];
	h->skin = skin; h->form = g_goreForm; h->kind = kind; h->holder = holder; h->hand = hand;
	h->bleed = 7.0f;
	h->on = true;
	return h;
}

/* a half that has just been torn off keeps bleeding from its cut for a few seconds */
static void half_bleed(const Half *h, float rate)
{
	if (h->bleed <= 0.0f || frand01() > rate) return;
	V3 up = rot_axis(h->up, h->axis, h->ang);
	V3 w = v3add(h->p, v3mul(up, k_halfCut[h->kind]));
	V3 out = v3mul(up, (h->kind & 1) ? 1.0f : -1.0f);
	V3 v = v3add(v3mul(h->v, 0.4f), v3add(v3mul(out, 0.6f), v3((frand01() - 0.5f) * 1.2f, frand01() * 0.6f, (frand01() - 0.5f) * 1.2f)));
	spawn_drop(w, v, 0.02f + 0.015f * frand01());
}

static void halves_update(void)
{
	for (int i = 0; i < MAX_HALVES; i++) {
		Half *h = &g_half[i];
		if (!h->on) continue;
		h->age += DT;                                           /* halves stay until the next round */
		if (h->bleed > 0.0f) h->bleed -= DT;
		if (h->carried) { half_bleed(h, 0.3f); continue; }      /* held in a hand: parts_update moves it */
		if (h->hold > 0.0f) {                                   /* still held up in the monster's hand */
			h->hold -= DT;
			V3 target = v3add(g_act[h->holder].hand[h->hand].H, v3mul(h->up, k_halfHold[h->kind]));
			V3 np = v3add(h->p, v3mul(v3sub(target, h->p), 0.5f));
			h->v = v3clamp(v3mul(v3sub(np, h->p), 1.0f / DT), 12.0f);
			h->p = np;
			h->ang += h->spin * 0.3f * DT;
			half_bleed(h, 0.55f);
			continue;
		}
		if (h->pooled && v3len(h->v) < 0.3f) { h->v = v3(0, 0, 0); half_bleed(h, 0.06f); continue; }   /* lying still */
		h->v.y -= GRAVITY * DT;
		h->p = v3add(h->p, v3mul(h->v, DT));
		h->ang += h->spin * DT;
		bool grounded = false;
		V3 gn = v3(0, 1, 0);
		for (int it = 0; it < 2; it++) {
			const short *lst; int ln = grid_list(h->p, &lst);
			for (int k = 0; k < ln; k++) {
				V3 n; float pen;
				if (!sphere_vs_solid(&g_solids[lst[k]], h->p, h->r, &n, &pen)) continue;
				h->p = v3add(h->p, v3mul(n, pen));
				float vn = v3dot(h->v, n);
				if (vn < 0.0f) {
					if (-vn > 2.5f) spawn_decal(v3sub(h->p, v3mul(n, h->r)), n, 0.5f, 0.8f, 0.2f);   /* a wet smack */
					h->v = v3sub(h->v, v3mul(n, 1.30f * vn));
				}
				if (n.y > 0.6f) { grounded = true; gn = n; h->v.x *= 0.95f; h->v.z *= 0.95f; h->spin *= 0.94f; }
			}
		}
		half_bleed(h, v3len(h->v) > 1.0f ? 0.35f : 0.06f);
		if (grounded && !h->pooled && v3len(h->v) < 1.2f) {      /* it has come to rest: a pool of blood slowly spreads under it */
			h->pooled = true;
			spawn_decal(v3sub(h->p, v3mul(gn, h->r)), gn, 0.4f, 1.3f, 0.22f);
		}
	}
}

/* torn apart: the cut sprays blood, throws out chunks of meat, organs and bone, and the arms fly off
 * (the two halves are separate, see spawn_half) */
static void rip_apart(V3 c, V3 away, int skin, bool armGibs)
{
	for (int i = 0; i < 16; i++) {
		V3 v = v3((frand01() - 0.5f) * 4.5f + away.x * 1.5f, 1.2f + frand01() * 3.2f, (frand01() - 0.5f) * 4.5f + away.z * 1.5f);
		V3 o = v3((frand01() - 0.5f) * 0.3f, (frand01() - 0.5f) * 0.3f, (frand01() - 0.5f) * 0.3f);
		int shape;
		float r;
		if (i < 2 && armGibs) { shape = 1; r = 0.10f; }                          /* 2 arms */
		else if (i < 5)  { shape = 4; r = 0.08f + 0.05f * frand01(); }      /* 3 organs */
		else if (i < 8)  { shape = 3; r = 0.05f + 0.03f * frand01(); }      /* 3 bone shards */
		else             { shape = 2; r = 0.04f + 0.05f * frand01(); }      /* 8 chunks of meat */
		spawn_gib(v3add(c, o), v, r, skin, shape);
	}
	for (int i = 0; i < 28; i++) {                                           /* the spray */
		V3 v = v3add(v3((frand01() - 0.5f) * 7.0f, 0.5f + frand01() * 5.0f, (frand01() - 0.5f) * 7.0f), v3mul(away, 1.0f));
		V3 o = v3((frand01() - 0.5f) * 0.4f, (frand01() - 0.5f) * 0.4f, (frand01() - 0.5f) * 0.4f);
		spawn_drop(v3add(c, o), v, 0.02f + 0.02f * frand01());
	}
	for (int i = 0; i < 5; i++) {                                            /* splats on the floor around it */
		float a = frand01() * 6.28f, d = 0.4f + frand01() * 1.5f, gy;
		V3 q = v3(c.x + cosf(a) * d, c.y, c.z + sinf(a) * d), gn;
		if (ground_below(q, &gy, &gn)) spawn_decal(v3(q.x, gy, q.z), gn, 0.35f + 0.4f * frand01(), 0.0f, 0.0f);
	}
	{
		float gy; V3 gn;                                                     /* ... and a pool right under it */
		if (ground_below(c, &gy, &gn)) spawn_decal(v3(c.x, gy, c.z), gn, 0.4f, 1.2f, 0.25f);
	}
	if (v3len(v3sub(c, g_act[0].pos)) < 5.0f) g_splat = fmaxf(g_splat, 0.9f);   /* it hits the screen too */
}

static void gibs_update(void)
{
	gore_update();
	for (int i = 0; i < MAX_GIBS; i++) {
		Gib *g = &g_gib[i];
		if (!g->on) continue;
		g->age += DT;                                      /* pieces stay until the next round */
		if (g->carried) continue;                          /* held in a hand: parts_update moves it */
		if (g->rest) continue;                             /* lying still: no physics needed */
		g->v.y -= GRAVITY * DT;
		g->p = v3add(g->p, v3mul(g->v, DT));
		g->ang += g->spin * DT;
		const bool wet = (g->shape == 2 || g->shape == 4);
		if (wet && g->life > 2.0f && frand01() < 0.18f && v3len(g->v) > 1.5f)      /* a trail of drops behind it */
			spawn_drop(g->p, v3mul(g->v, 0.15f), 0.018f + 0.01f * frand01());
		for (int it = 0; it < 2; it++) {
			const short *lst; int ln = grid_list(g->p, &lst);
			for (int k = 0; k < ln; k++) {
				V3 n; float pen;
				if (!sphere_vs_solid(&g_solids[lst[k]], g->p, g->r, &n, &pen)) continue;
				g->p = v3add(g->p, v3mul(n, pen));
				float vn = v3dot(g->v, n);
				if (vn < 0.0f) {
					if (wet && -vn > 1.8f) {                                      /* a wet smack leaves a splat */
						spawn_decal(v3sub(g->p, v3mul(n, g->r)), n, 0.16f + g->r * 2.5f, 0.0f, 0.0f);
						if (-vn > 3.2f) sfx_play(4 /* SFX_SPLAT */, &g->p, 0.3f, 1.25f + 0.3f * frand01());
					}
					g->v = v3sub(g->v, v3mul(n, 1.35f * vn));
				}
				if (n.y > 0.6f) {
					g->v.x *= 0.96f; g->v.z *= 0.96f; g->spin *= 0.95f;
					if (v3len(g->v) < 0.35f) { g->rest = true; g->v = v3(0, 0, 0); g->spin = 0.0f; }
				}
			}
		}
	}
}

/* ---------------------------------------------------------------------------
 *  SOUND EFFECTS.  Every sound is built in code at start-up (a few short samples, about 50 KB in total) and played
 *  on its own DSP channels (8..15 for one-shot sounds, 16 for the rubber loop; the voice chat uses 0..4).
 *    hand / body hits : the sound depends on what you touched (carpet, wallpaper wall, concrete), louder = faster hit
 *    rip              : wet splatter
 *    pulling a person : a rubber squeak that gets higher and louder the more they stretch
 *  Sounds from other people / bots are positional (quieter far away, from the left or right side).
 * ------------------------------------------------------------------------- */
#define SFX_RATE        16000
#define SFX_VOICES      8
#define SFX_CH0         8
#define SFX_LOOP_CH     16
#define SFX_VOLUME      1.0f      /* master volume of all sound effects (0.0 .. 1.0) */
#define SFX_BODY_MIN    2.6f      /* body must hit something this fast (m/s) to make a thud */

enum { SFX_CARPET, SFX_WALL, SFX_CONC, SFX_THUD, SFX_SPLAT, SFX_RUBBER, SFX_N };
static const int   k_sfxLen[SFX_N]  = { 2800, 2600, 3400, 4200, 11000, 3200 };
static const u32   k_sfxGap[SFX_N]  = { 70, 70, 70, 110, 120, 0 };                /* shortest time between two of the same sound (ms) */
static const float k_sfxGain[SFX_N] = { 0.80f, 0.85f, 0.90f, 1.00f, 1.00f, 0.55f };

static struct {
	bool  ok;
	s16  *mem;
	int   off[SFX_N];
	ndspWaveBuf wb[SFX_VOICES];
	int   next;
	u64   lastMs[SFX_N];
	ndspWaveBuf loopWb;
	bool  loopOn;
	float loopVol, loopAmt, loopL, loopR;
} g_sfx;

static int   g_dsp = 0;                    /* 0 not tried yet, 1 sound hardware is up, -1 it would not start */
static float g_sfxStretchAmt = 0.0f;       /* how stretched the most stretched person is right now (0..1) */
static V3    g_sfxStretchPos;
static u32   g_sfxSeed = 0x2468ACEu;

static float sfx_rnd(void)                 /* -1 .. 1 */
{
	g_sfxSeed = g_sfxSeed * 1664525u + 1013904223u;
	return (float)(g_sfxSeed >> 8) / 8388608.0f - 1.0f;
}

/* the sound hardware is shared by the voice chat and the effects: it is started once and stopped when the game exits */
static bool dsp_acquire(void)
{
	if (g_dsp == 0) {
		if (R_SUCCEEDED(ndspInit())) { ndspSetOutputMode(NDSP_OUTPUT_STEREO); g_dsp = 1; }
		else g_dsp = -1;
	}
	return g_dsp == 1;
}

/* build one sample as floats (-1..1 before normalising) */
static void sfx_gen(int id, float *o, int n)
{
	const float R = (float)SFX_RATE, TP = 2.0f * PI_F;
	float ph = 0.0f, lp = 0.0f, lp2 = 0.0f;
	float bs[7], bf[7], ba[7];                               /* the little "bubbles" inside the splatter */
	for (int k = 0; k < 7; k++) {
		bs[k] = 0.03f + 0.055f * (float)k + 0.02f * (sfx_rnd() * 0.5f + 0.5f);
		bf[k] = 320.0f + 420.0f * (sfx_rnd() * 0.5f + 0.5f);
		ba[k] = 0.35f + 0.25f * (sfx_rnd() * 0.5f + 0.5f);
	}
	for (int i = 0; i < n; i++) {
		float t = (float)i / R, nz = sfx_rnd(), s = 0.0f;
		switch (id) {
		case SFX_CARPET:                                    /* soft, low, muffled thump */
			ph += TP * (55.0f + 45.0f * expf(-t * 40.0f)) / R;
			lp += (nz - lp) * 0.12f;
			s = sinf(ph) * 0.8f * expf(-t * 38.0f) + lp * 2.0f * expf(-t * 55.0f);
			break;
		case SFX_WALL:                                      /* dull knock */
			ph += TP * (150.0f + 110.0f * expf(-t * 45.0f)) / R;
			lp += (nz - lp) * 0.35f;
			s = sinf(ph) * 0.85f * expf(-t * 34.0f) + lp * 1.1f * expf(-t * 70.0f) + sinf(TP * 420.0f * t) * 0.25f * expf(-t * 90.0f);
			break;
		case SFX_CONC:                                      /* hard click with a ring */
			ph += TP * (210.0f + 90.0f * expf(-t * 50.0f)) / R;
			lp += (nz - lp) * 0.5f;
			s = (nz - lp) * expf(-t * 260.0f) + sinf(ph) * 0.6f * expf(-t * 28.0f)
			  + sinf(TP * 1180.0f * t) * 0.28f * expf(-t * 45.0f) + sinf(TP * 1730.0f * t) * 0.15f * expf(-t * 60.0f);
			break;
		case SFX_THUD:                                      /* heavy body hit */
			ph += TP * (45.0f + 55.0f * expf(-t * 22.0f)) / R;
			lp += (nz - lp) * 0.06f;
			s = sinf(ph) * expf(-t * 14.0f) + lp * 2.5f * expf(-t * 30.0f);
			break;
		case SFX_SPLAT: {                                   /* crack + wet noise + low thump + bubbles */
			float a = 0.45f - 0.35f * fminf(t / 0.4f, 1.0f);
			lp += (nz - lp) * a;
			s = lp * 1.9f * expf(-t * 7.0f) * (1.0f - expf(-t * 600.0f));
			lp2 += (nz - lp2) * 0.6f;
			s += (nz - lp2) * 0.9f * expf(-t * 140.0f);
			ph += TP * (60.0f + 70.0f * expf(-t * 22.0f)) / R;
			s += sinf(ph) * 0.8f * expf(-t * 16.0f);
			for (int k = 0; k < 7; k++) {
				float dt = t - bs[k];
				if (dt >= 0.0f && dt < 0.10f)
					s += sinf(TP * bf[k] * (dt - 2.25f * dt * dt)) * ba[k] * expf(-dt * 30.0f) * (1.0f - expf(-dt * 500.0f));
			}
			break;
		}
		default: {                                          /* SFX_RUBBER: a loop, every wave fits whole times so it has no seam */
			float u = (float)i / (float)n;
			s = (sinf(TP * 140.0f * u + 2.2f * sinf(TP * 5.0f * u)) * 0.6f
			   + sinf(TP * 283.0f * u + 1.4f * sinf(TP * 3.0f * u)) * 0.3f
			   + sinf(TP * 421.0f * u) * 0.14f) * (0.75f + 0.25f * sinf(TP * 7.0f * u));
			break;
		}
		}
		if (id != SFX_RUBBER) {
			s *= fminf(1.0f, (float)i / 20.0f);              /* no click at the start */
			if (i > n - 64) s *= (float)(n - i) / 64.0f;     /* ... or at the end */
		}
		o[i] = s;
	}
}

static void sfx_init(void)
{
	if (g_sfx.ok || !dsp_acquire()) return;
	int total = 0;
	for (int i = 0; i < SFX_N; i++) { g_sfx.off[i] = total; total += k_sfxLen[i]; }
	g_sfx.mem = (s16 *)linearAlloc(sizeof(s16) * (size_t)total);
	if (!g_sfx.mem) return;
	static float tmp[11000];
	for (int id = 0; id < SFX_N; id++) {
		int n = k_sfxLen[id];
		sfx_gen(id, tmp, n);
		float peak = 0.001f;
		for (int i = 0; i < n; i++) if (fabsf(tmp[i]) > peak) peak = fabsf(tmp[i]);
		float k = k_sfxGain[id] * 0.9f * 32767.0f / peak;
		for (int i = 0; i < n; i++) g_sfx.mem[g_sfx.off[id] + i] = (s16)clampf(tmp[i] * k, -32767.0f, 32767.0f);
	}
	DSP_FlushDataCache(g_sfx.mem, (u32)(sizeof(s16) * (size_t)total));
	float mix[12];
	memset(mix, 0, sizeof(mix));
	mix[0] = mix[1] = 1.0f;
	for (int v = 0; v <= SFX_VOICES; v++) {
		int ch = (v < SFX_VOICES) ? SFX_CH0 + v : SFX_LOOP_CH;
		ndspChnReset(ch);
		ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
		ndspChnSetRate(ch, (float)SFX_RATE);
		ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
		ndspChnSetMix(ch, mix);
		ndspChnSetPaused(ch, false);
	}
	g_sfx.ok = true;
}

static void sfx_shutdown(void)
{
	if (g_sfx.ok) {
		for (int v = 0; v < SFX_VOICES; v++) ndspChnWaveBufClear(SFX_CH0 + v);
		ndspChnWaveBufClear(SFX_LOOP_CH);
	}
	if (g_sfx.mem) linearFree(g_sfx.mem);
	memset(&g_sfx, 0, sizeof(g_sfx));
	if (g_dsp == 1) { ndspExit(); g_dsp = 0; }
}

/* loudness left / right for a sound at pos (NULL = it is yours: full volume, centred) */
static bool sfx_mix_for(const V3 *pos, float vol, float *l, float *r)
{
	vol = clampf(vol * SFX_VOLUME, 0.0f, 1.0f);
	if (pos) {
		const Actor *me = &g_act[0];
		V3 d = v3sub(*pos, me->pos);
		float dist = v3len(d);
		vol *= 1.0f - 0.95f * clampf((dist - 4.0f) / 22.0f, 0.0f, 1.0f);
		float pan = 0.0f;
		if (dist > 1.0f) pan = v3dot(v3mul(d, 1.0f / dist), v3(cosf(me->yaw), 0.0f, -sinf(me->yaw)));
		*l = vol * (pan > 0.0f ? 1.0f - 0.6f * pan : 1.0f);
		*r = vol * (pan < 0.0f ? 1.0f + 0.6f * pan : 1.0f);
	} else {
		*l = *r = vol;
	}
	return fmaxf(*l, *r) > 0.02f;
}

static void sfx_play(int id, const V3 *pos, float vol, float pitch)
{
	if (!g_sfx.ok || id < 0 || id >= SFX_N) return;
	u64 now = osGetTime();
	if (now - g_sfx.lastMs[id] < (u64)k_sfxGap[id]) return;
	float l, r;
	if (!sfx_mix_for(pos, vol, &l, &r)) return;
	g_sfx.lastMs[id] = now;
	int v = -1;
	for (int k = 0; k < SFX_VOICES; k++) {                          /* a channel that is not busy, else take over the oldest */
		int c = (g_sfx.next + k) % SFX_VOICES;
		int st = g_sfx.wb[c].status;
		if (st != NDSP_WBUF_QUEUED && st != NDSP_WBUF_PLAYING) { v = c; break; }
	}
	if (v < 0) v = g_sfx.next;
	g_sfx.next = (v + 1) % SFX_VOICES;
	int ch = SFX_CH0 + v;
	ndspChnWaveBufClear(ch);
	float mix[12];
	memset(mix, 0, sizeof(mix));
	mix[0] = l; mix[1] = r;
	ndspChnSetMix(ch, mix);
	ndspChnSetRate(ch, (float)SFX_RATE * pitch);
	ndspChnSetPaused(ch, false);
	ndspWaveBuf *wb = &g_sfx.wb[v];
	memset(wb, 0, sizeof(*wb));
	wb->data_pcm16 = g_sfx.mem + g_sfx.off[id];
	wb->nsamples = (u32)k_sfxLen[id];
	ndspChnWaveBufAdd(ch, wb);
}

/* what is the nearest thing a ball of radius r at p touches?  Returns the SFX_ hit sound of its surface, or -1 */
static int sfx_surface_at(V3 p, float r)
{
	const short *lst; int ln = grid_list(p, &lst);
	int best = -1;
	float bestDepth = -1e9f;
	for (int li = 0; li < ln; li++) {
		const Solid *s = &g_solids[lst[li]];
		V3 dc = v3sub(p, s->c);
		float rr = s->br + r;
		if (v3dot(dc, dc) > rr * rr) continue;
		V3 q = rotx_inv(dc, s->cs, s->sn);
		const float h[3] = { s->h.x, s->h.y, s->h.z }, qa[3] = { q.x, q.y, q.z };
		float d[3], d2 = 0.0f;
		for (int a = 0; a < 3; a++) {
			d[a] = qa[a] - clampf(qa[a], -h[a], h[a]);
			d2 += d[a] * d[a];
		}
		if (d2 > r * r) continue;
		int ax = 0;
		float sg = 1.0f, depth;
		if (d2 > 1e-10f) {                                      /* outside the box: the face the ball is nearest to */
			for (int a = 1; a < 3; a++) if (fabsf(d[a]) > fabsf(d[ax])) ax = a;
			sg = d[ax] < 0.0f ? -1.0f : 1.0f;
			depth = r - sqrtf(d2);
		} else {                                                /* centre inside the box: the face it is closest to leaving through */
			float bd = 1e9f;
			for (int a = 0; a < 3; a++) if (h[a] - fabsf(qa[a]) < bd) { bd = h[a] - fabsf(qa[a]); ax = a; }
			sg = qa[ax] < 0.0f ? -1.0f : 1.0f;
			depth = r + bd;
		}
		if (depth > bestDepth) {
			bestDepth = depth;
			int tex = face_tex(s, ax, sg > 0.0f ? 1 : -1);
			best = (tex == T_CARPET || tex == T_RUG || tex == T_COUCH) ? SFX_CARPET : ((tex == T_CONC || tex == T_BRICK) ? SFX_CONC : SFX_WALL);
		}
	}
	return best;
}

/* play the hit sound of whatever is at p.  who = 0: it is your own sound (not positional) */
static void sfx_hit_at(V3 p, float r, float vol, int who)
{
	if (!g_sfx.ok) return;
	int id = sfx_surface_at(p, r);
	if (id < 0) return;
	sfx_play(id, who == 0 ? NULL : &p, vol, 0.92f + 0.16f * frand01());
}

static void sfx_hand_hit(int e, V3 p, float vin)               /* a hand has just touched something at speed vin (m/s) */
{
	if (vin < (e == 0 ? 0.5f : 1.2f)) return;
	float vol = clampf(0.30f + vin * 0.10f, 0.30f, 1.0f);
	if (e != 0) vol *= 0.5f;
	sfx_hit_at(p, HAND_R + 0.07f, vol, e);
}

static void sfx_body_impact(const Actor *a, float spd)        /* a body hit something hard (a landing, a wall, a throw) */
{
	bool self = (a == &g_act[0]);
	float vol = clampf(0.25f + spd * 0.09f, 0.25f, 1.0f);
	if (!self) vol *= 0.8f;
	sfx_play(SFX_THUD, self ? NULL : &a->pos, vol, 0.9f + 0.2f * frand01());
	sfx_hit_at(a->pos, BODY_R + 0.08f, vol * 0.7f, self ? 0 : 1);
}

/* once per rendered frame: the rubber squeak follows how stretched the most stretched person is */
static void sfx_stretch_apply(bool active)
{
	if (!g_sfx.ok) return;
	float amt = active ? g_sfxStretchAmt : 0.0f;
	float target = (amt > 0.02f) ? 0.25f + 0.75f * amt : 0.0f;
	g_sfx.loopVol += (target - g_sfx.loopVol) * 0.3f;
	g_sfx.loopAmt += (amt - g_sfx.loopAmt) * 0.2f;
	if (!g_sfx.loopOn) {
		if (target <= 0.0f) return;
		ndspChnWaveBufClear(SFX_LOOP_CH);
		memset(&g_sfx.loopWb, 0, sizeof(g_sfx.loopWb));
		g_sfx.loopWb.data_pcm16 = g_sfx.mem + g_sfx.off[SFX_RUBBER];
		g_sfx.loopWb.nsamples = (u32)k_sfxLen[SFX_RUBBER];
		g_sfx.loopWb.looping = true;
		ndspChnWaveBufAdd(SFX_LOOP_CH, &g_sfx.loopWb);
		g_sfx.loopOn = true;
		g_sfx.loopL = g_sfx.loopR = -1.0f;                       /* force the first volume update */
	}
	if (target <= 0.0f && g_sfx.loopVol < 0.03f) {                  /* faded out: stop */
		ndspChnWaveBufClear(SFX_LOOP_CH);
		g_sfx.loopOn = false;
		g_sfx.loopVol = 0.0f;
		g_sfx.loopAmt = 0.0f;
		return;
	}
	ndspChnSetRate(SFX_LOOP_CH, (float)SFX_RATE * (0.70f + 0.95f * g_sfx.loopAmt));   /* the more stretched, the higher */
	float l, r;
	sfx_mix_for(&g_sfxStretchPos, g_sfx.loopVol, &l, &r);
	if (fabsf(l - g_sfx.loopL) > 0.01f || fabsf(r - g_sfx.loopR) > 0.01f) {
		float mix[12];
		memset(mix, 0, sizeof(mix));
		mix[0] = l; mix[1] = r;
		ndspChnSetMix(SFX_LOOP_CH, mix);
		g_sfx.loopL = l; g_sfx.loopR = r;
	}
}

/* ---------------------------------------------------------------------------
 *  FOOTBALLS (hangout only).  Two footballs you can grab (hold grab near one), carry and throw (let go while swinging your arm).
 *  Whoever grabbed / threw a ball last is its "owner" and sends its position 15x/s while it moves; everybody else's game follows
 *  those messages and runs the same simple physics in between, so a ball that stops moving costs no network traffic at all.
 * ------------------------------------------------------------------------- */
#define NUM_BALLS        14         /* 0..1 = the two hangout footballs, 2..13 = props spawned in the sandbox */
#define NUM_FOOTBALLS    2
#define BALL_R           0.12f      /* collision radius                           */
#define BALL_GRAB_R      0.42f      /* a hand this close (to the ball centre) can pick it up */
#define BALL_MAX_SPEED   14.0f      /* fastest possible throw (m/s)               */
#define BALL_BOUNCE      0.55f

typedef struct {
	V3    p, v, hv, ax;             /* position, velocity, smoothed hand velocity (throw speed), long axis of the football */
	bool  held, mine, rheld;        /* I hold it / I am its owner (I send it) / somebody else holds it (follow them) */
	int   hand;
	float sendT, rT;
	int   kind;                     /* 0 football, 1 box, 2 ball, 3 barrel */
	bool  on;                       /* props: this one exists */
} Ball;
static const float k_propR[4] = { 0.12f, 0.22f, 0.26f, 0.22f };   /* collision radius per kind */
static float ball_r(const Ball *b) { return k_propR[b->kind & 3]; }
static Ball g_ball[NUM_BALLS];

static bool balls_active(void) { return g_online && (g_zone == 1 || g_zone == 3) && g_scene == SC_GAME; }
static bool ball_live(int i)    /* does this ball / prop exist in the place you are in? */
{
	if (!balls_active()) return false;
	return (i < NUM_FOOTBALLS) ? (g_zone == 1) : (g_zone == 3 && g_ball[i].on);
}
static void net_send_prop_off(int i);

static void ball_home(int i)
{
	Ball *b = &g_ball[i];
	memset(b, 0, sizeof(*b));
	b->p = v3(i == 0 ? -1.5f : 1.5f, 1.0f, 4.0f);
	b->ax = v3(1, 0, 0);
}

static void balls_reset(void)
{
	for (int i = 0; i < NUM_BALLS; i++) ball_home(i);
}

/* is a hand close to a football?  (then the grab button picks the ball up instead of hanging on the floor) */
static bool ball_near_hand(V3 H)
{
	if (!balls_active()) return false;
	for (int i = 0; i < NUM_BALLS; i++)
		if (ball_live(i) && !g_ball[i].rheld && v3len(v3sub(H, g_ball[i].p)) < BALL_GRAB_R * 1.4f) return true;
	return false;
}

/* a football flies nose first and lies flat when it rests */
static void ball_aim(Ball *b, V3 want)
{
	float sp = v3len(b->v);
	V3 t = want;
	if (sp > 1.5f) t = v3norm(b->v);
	else { t = v3(t.x, t.y * 0.85f, t.z); }
	if (v3len(t) < 0.05f) t = b->ax;
	b->ax = v3norm(v3add(b->ax, v3mul(v3sub(t, b->ax), 0.15f)));
	if (v3len(b->ax) < 0.05f) b->ax = v3(1, 0, 0);
}

static void ball_physics(int i)
{
	Ball *b = &g_ball[i];
	b->v.y -= GRAVITY * DT;
	b->v = v3mul(b->v, 1.0f - 0.08f * DT);
	b->p = v3add(b->p, v3mul(b->v, DT));
	float hard = 0.0f;
	bool ground = false;
	for (int it = 0; it < 3; it++) {
		bool any = false;
		const short *lst; int ln = grid_list(b->p, &lst);
		for (int li = 0; li < ln; li++) {
			V3 n; float pen;
			if (!sphere_vs_solid(&g_solids[lst[li]], b->p, ball_r(b), &n, &pen)) continue;
			b->p = v3add(b->p, v3mul(n, pen));
			float vn = v3dot(b->v, n);
			if (vn < 0.0f) {
				if (-vn > hard) hard = -vn;
				b->v = v3sub(b->v, v3mul(n, vn * (-vn > 0.6f ? 1.0f + (b->kind == 2 ? 0.85f : BALL_BOUNCE) : 1.0f)));
			}
			if (n.y > 0.6f) ground = true;
			any = true;
		}
		if (!any) break;
	}
	if (ground) {
		float f = clampf(1.0f - 1.2f * DT, 0.0f, 1.0f);
		b->v.x *= f; b->v.z *= f;
		if (v3len(b->v) < 0.3f) b->v = v3(0, 0, 0);
	}
	if (hard > 2.0f) sfx_play(SFX_THUD, &b->p, clampf(0.15f + hard * 0.07f, 0.15f, 0.7f), 1.4f);
	if (v3len(b->v) > 0.4f) b->sendT = 1.0f;
	if (b->p.y < -6.0f || fabsf(b->p.x) > 20.0f || fabsf(b->p.z) > 20.0f) {
		if (i >= NUM_FOOTBALLS) { net_send_prop_off(i); b->on = false; b->mine = false; b->held = false; return; }       /* a prop that fell out of the world is gone */
		bool m = b->mine; ball_home(i); b->mine = m; b->sendT = 1.0f;
	}
}

static void balls_update(const GameInput *in)
{
	if (!balls_active()) {
		for (int i = 0; i < NUM_BALLS; i++) { g_ball[i].held = false; g_ball[i].rheld = false; }
		return;
	}
	const Actor *me = &g_act[0];
	bool used[2] = { false, false };
	for (int i = 0; i < NUM_BALLS; i++) if (g_ball[i].held) used[g_ball[i].hand] = true;
	for (int i = 0; i < NUM_BALLS; i++) {
		Ball *b = &g_ball[i];
		if (!ball_live(i)) continue;
		if (b->held) {
			int h = b->hand;
			bool wants = me->alive && !me->armOff[h] && (in->grabA || in->grabH[h]);
			if (!wants) {                                              /* let go while swinging = THROW */
				b->held = false;
				b->mine = true;
				b->v = v3clamp(v3mul(b->hv, 1.2f), BALL_MAX_SPEED);
				b->sendT = 1.5f;
			} else {
				V3 np = me->hand[h].H;
				V3 dv = v3mul(v3sub(np, b->p), 1.0f / DT);
				b->hv = v3add(b->hv, v3mul(v3sub(dv, b->hv), 0.4f));
				b->p = np;
				b->v = b->hv;
				b->sendT = 1.0f;
				ball_aim(b, yaw_rot(v3(0, 0, 1), me->yaw));
				continue;
			}
		} else if (b->rheld) {                                         /* somebody else carries it: follow their messages */
			b->rT -= DT;
			if (b->rT <= 0.0f) b->rheld = false;
			else { b->p = v3add(b->p, v3mul(b->v, DT)); ball_aim(b, b->ax); continue; }
		} else {
			for (int h = 0; h < 2; h++) {
				if (used[h] || !me->alive || me->armOff[h] || !(in->grabA || in->grabH[h]) || me->hand[h].held >= 0) continue;
				if (v3len(v3sub(me->hand[h].H, b->p)) >= BALL_GRAB_R) continue;
				b->held = true; b->hand = h; b->mine = true; b->hv = v3(0, 0, 0); b->v = v3(0, 0, 0);
				b->p = me->hand[h].H; b->sendT = 1.0f;
				used[h] = true;
				break;
			}
			if (b->held) continue;
		}
		if (b->sendT > 0.0f) b->sendT -= DT;
		ball_physics(i);
		ball_aim(b, b->ax);
	}
}

/* ---- SANDBOX props: little boxes, balls and barrels you can spawn, grab, carry and throw (everybody in the sandbox sees them) ---- */
static int g_propNext = NUM_FOOTBALLS;

static void prop_spawn(int kind)
{
	if (!balls_active() || g_zone != 3) return;
	const Actor *me = &g_act[0];
	const int np = NUM_BALLS - NUM_FOOTBALLS;
	int slot = -1;
	for (int k = 0; k < np; k++) {
		int i = NUM_FOOTBALLS + (g_propNext - NUM_FOOTBALLS + k) % np;
		if (!g_ball[i].on) { slot = i; break; }
	}
	if (slot < 0) slot = g_propNext;                       /* all of them are in use: replace the next one in line */
	g_propNext = NUM_FOOTBALLS + (slot - NUM_FOOTBALLS + 1) % np;
	Ball *b = &g_ball[slot];
	memset(b, 0, sizeof(*b));
	b->on = true;
	b->kind = clampi(kind, 1, 3);
	b->mine = true;
	V3 f = v3(-sinf(me->yaw) * cosf(me->pitch), sinf(me->pitch), -cosf(me->yaw) * cosf(me->pitch));
	b->p = v3add(me->pos, v3add(v3mul(f, 1.1f), v3(0.0f, 0.3f, 0.0f)));
	resolve_sphere(&b->p, ball_r(b), NULL);
	b->v = v3mul(f, 3.0f);
	b->ax = v3(1, 0, 0);
	b->sendT = 1.5f;
}

static void prop_clear_all(void)
{
	for (int i = NUM_FOOTBALLS; i < NUM_BALLS; i++)
		if (g_ball[i].on) { net_send_prop_off(i); g_ball[i].on = false; g_ball[i].held = false; g_ball[i].mine = false; }
}

/* ---------------------------------------------------------------------------
 *  LOOSE BODY PARTS.  As the monster you can grab any torn-off piece (a head, a chest, a belly, a ripped-off arm)
 *  with a hand that is set to grab, carry it around and THROW it by letting go while swinging your arm.
 *  (Online, the carrying and throwing is shown on your own screen; other players see the piece where it lands.)
 * ------------------------------------------------------------------------- */
#define PART_GRAB_R     0.45f      /* a hand this close to a piece's surface can pick it up */
#define PART_MAX_SPEED  14.0f      /* fastest possible throw (m/s) */
static bool g_partHeld[2];         /* [hand] that hand is carrying a piece */

static bool part_near_hand(V3 H)
{
	if (!g_act[0].monster || !g_act[0].alive) return false;
	for (int i = 0; i < MAX_HALVES; i++) {
		const Half *q = &g_half[i];
		if (q->on && !q->carried && v3len(v3sub(H, q->p)) < (PART_GRAB_R + q->r) * 1.3f) return true;
	}
	for (int i = 0; i < MAX_GIBS; i++) {
		const Gib *g = &g_gib[i];
		if (g->on && g->shape == 1 && !g->carried && v3len(v3sub(H, g->p)) < (PART_GRAB_R + g->r) * 1.3f) return true;
	}
	return false;
}

static void parts_update(const GameInput *in)
{
	const Actor *me = &g_act[0];
	const bool can = me->alive && me->monster;
	bool busy[2] = { false, false };
	g_partHeld[0] = g_partHeld[1] = false;

	/* pieces already in a hand: follow it, or fly off when you let go */
	for (int i = 0; i < MAX_HALVES; i++) {
		Half *q = &g_half[i];
		if (!q->on || !q->carried) continue;
		int h = q->cHand;
		bool wants = can && !me->armOff[h] && me->hand[h].held < 0 && (in->grabA || in->grabH[h]);
		if (!wants) {
			q->carried = false;
			q->pooled = false;
			q->hold = 0.0f;
			q->v = v3clamp(v3mul(q->hv, 1.2f), PART_MAX_SPEED);
			q->spin = (frand01() - 0.5f) * 8.0f;
			continue;
		}
		V3 np = v3add(me->hand[h].H, v3mul(q->up, k_halfHold[q->kind]));
		V3 dv = v3mul(v3sub(np, q->p), 1.0f / DT);
		q->hv = v3add(q->hv, v3mul(v3sub(dv, q->hv), 0.4f));
		q->p = np;
		q->v = q->hv;
		busy[h] = true;
		g_partHeld[h] = true;
	}
	for (int i = 0; i < MAX_GIBS; i++) {
		Gib *g = &g_gib[i];
		if (!g->on || !g->carried) continue;
		int h = g->cHand;
		bool wants = can && !me->armOff[h] && me->hand[h].held < 0 && (in->grabA || in->grabH[h]);
		if (!wants) {
			g->carried = false;
			g->rest = false;
			g->v = v3clamp(v3mul(g->hv, 1.2f), PART_MAX_SPEED);
			g->spin = (frand01() - 0.5f) * 12.0f;
			continue;
		}
		V3 np = me->hand[h].H;
		V3 dv = v3mul(v3sub(np, g->p), 1.0f / DT);
		g->hv = v3add(g->hv, v3mul(v3sub(dv, g->hv), 0.4f));
		g->p = np;
		g->v = g->hv;
		busy[h] = true;
		g_partHeld[h] = true;
	}

	/* a hand that is set to grab and is near a loose piece picks it up */
	for (int h = 0; h < 2; h++) {
		if (busy[h] || !can || me->armOff[h] || me->hand[h].held >= 0 || me->hand[h].grabbed) continue;
		if (!(in->grabA || in->grabH[h])) continue;
		V3 H = me->hand[h].H;
		int bt = -1, bi = -1;
		float bd = PART_GRAB_R;
		for (int i = 0; i < MAX_HALVES; i++) {
			const Half *q = &g_half[i];
			if (!q->on || q->carried) continue;
			float d = v3len(v3sub(H, q->p)) - q->r;
			if (d < bd) { bd = d; bt = 0; bi = i; }
		}
		for (int i = 0; i < MAX_GIBS; i++) {
			const Gib *g = &g_gib[i];
			if (!g->on || g->shape != 1 || g->carried) continue;
			float d = v3len(v3sub(H, g->p)) - g->r;
			if (d < bd) { bd = d; bt = 1; bi = i; }
		}
		if (bi < 0) continue;
		if (bt == 0) {
			Half *q = &g_half[bi];
			q->carried = true; q->cHand = h; q->hv = v3(0, 0, 0); q->v = v3(0, 0, 0); q->hold = 0.0f; q->pooled = false;
		} else {
			Gib *g = &g_gib[bi];
			g->carried = true; g->cHand = h; g->hv = v3(0, 0, 0); g->v = v3(0, 0, 0); g->rest = false;
		}
		g_partHeld[h] = true;
	}
}

/* ---- holding and ripping ---- */
static void release_hand(Actor *m, int h)
{
	Hand *hd = &m->hand[h];
	int vi = hd->held;
	if (vi < 0) return;
	hd->held = -1;
	Actor *v = &g_act[vi];
	if (m->hand[0].held != vi && m->hand[1].held != vi) {     /* nobody holds them any more */
		v->holder = -1;
		v->tear = 0.0f;
		v->tearBase = 1e9f;
		V3 tv = v3clamp(v3mul(v->throwVel, THROW_BOOST), THROW_MAX_SPEED);
		v->throwVel = v3(0, 0, 0);
		v->heldFor = 0.0f;
		if (v->alive && v3len(tv) >= THROW_MIN_SPEED) {       /* let go while swinging = THROW */
			v->vel = tv;
			v->fly = THROW_FLY_T;
			v->stun = 0.0f;
			g_shake = fmaxf(g_shake, 0.35f);
			if (m == &g_act[0] && g_online) net_send_throw(vi, tv);
		} else {
			v->stun = 0.5f;
		}
	}
}

/* ---------------------------------------------------------------------------
 *  WHERE you grab decides what tears.  Every hand that holds somebody remembers which PART it holds:
 *     PART_BODY  chest / belly      PART_HEAD  the head      PART_ARML / PART_ARMR  their left / right arm
 *  Pulling a held person apart with both hands then does:
 *     a HEAD in either hand ........ the head comes off (that person dies)
 *     an ARM in one or both hands .. that arm / those arms come off (they live on but can never use them again)
 *     BODY in both hands ........... the body tears in half (that person dies)
 * ------------------------------------------------------------------------- */
enum { PART_BODY, PART_HEAD, PART_ARML, PART_ARMR };
enum { RIP_HALVES, RIP_HEAD, RIP_ARMS };

static int rip_kind(int pl, int pr, int *armMask)      /* armMask: bit 0 = their left arm, bit 1 = their right arm */
{
	*armMask = 0;
	if (pl == PART_HEAD || pr == PART_HEAD) return RIP_HEAD;
	if (pl >= PART_ARML) *armMask |= 1 << (pl - PART_ARML);
	if (pr >= PART_ARML) *armMask |= 1 << (pr - PART_ARML);
	return *armMask ? RIP_ARMS : RIP_HALVES;
}

/* WHAT you tear off is chosen on the bottom screen (the strip of buttons while you are the monster), not by where you hold.
 * The choice decides which PART each of your hands "holds", and the rest of the ripping code works from that. */
enum { RS_LARM, RS_RARM, RS_BOTH, RS_HEAD, RS_HALF, RS_N };
static int g_ripSel = RS_HALF;
static const char *k_ripNames[RS_N] = { "THEIR LEFT ARM", "THEIR RIGHT ARM", "BOTH THEIR ARMS", "THE HEAD (KILLS)", "RIP IN HALF (KILLS)" };
static int rip_sel_part(int h)
{
	switch (g_ripSel) {
	case RS_LARM: return h == 0 ? PART_ARML : PART_BODY;
	case RS_RARM: return h == 0 ? PART_ARMR : PART_BODY;
	case RS_BOTH: return h == 0 ? PART_ARML : PART_ARMR;
	case RS_HEAD: return h == 0 ? PART_HEAD : PART_BODY;
	default:      return PART_BODY;
	}
}

/* which part of victim v is the monster's hand h nearest to? (arms that are already gone can not be picked) */
__attribute__((unused)) static int pick_part(const Actor *m, int h, const Actor *v)
{
	V3 p = m->hand[h].H;
	V3 fw = yaw_rot(v3(0, 0, 1), v->yaw);
	V3 headC = v3add(v->pos, v3add(v3(0, 0.19f, 0), v3mul(fw, 0.09f)));
	V3 bodyC = v3add(v->pos, v3(0, -0.20f, 0));
	int best = PART_BODY;
	float bd = v3len(v3sub(p, bodyC)) - 0.30f;
	float dh = v3len(v3sub(p, headC)) - 0.20f;
	if (dh < bd) { best = PART_HEAD; bd = dh; }
	for (int s = 0; s < 2; s++) {
		if (v->armOff[s]) continue;
		const Hand *vh = &v->hand[s];
		V3 sh = shoulder_pos(v, s);
		float d = v3len(v3sub(p, vh->H));
		d = fminf(d, v3len(v3sub(p, vh->elbow)));
		d = fminf(d, v3len(v3sub(p, v3mul(v3add(vh->H, vh->elbow), 0.5f))));
		d = fminf(d, v3len(v3sub(p, v3mul(v3add(sh, vh->elbow), 0.5f))));
		d -= 0.10f;
		if (d < bd) { best = PART_ARML + s; bd = d; }
	}
	return best;
}

/* an arm of actor vi comes off (does nothing if it is already gone): it flies away, blood sprays from the shoulder */
static void arm_off(int vi, int s, V3 at, V3 away)
{
	Actor *v = &g_act[vi];
	if (s < 0 || s > 1 || v->armOff[s]) return;
	v->armOff[s] = true;
	v->bleed = 8.0f;
	g_goreForm = mdl_char(v);
	V3 sh = shoulder_pos(v, s);
	spawn_gib(at, v3((frand01() - 0.5f) * 3.0f + away.x * 2.0f, 2.0f + frand01() * 2.5f, (frand01() - 0.5f) * 3.0f + away.z * 2.0f), 0.10f, v->skin, 1);
	for (int i = 0; i < 18; i++) {
		V3 vel = v3((frand01() - 0.5f) * 4.0f + away.x, 0.5f + frand01() * 3.0f, (frand01() - 0.5f) * 4.0f + away.z);
		V3 o = v3((frand01() - 0.5f) * 0.1f, (frand01() - 0.5f) * 0.1f, (frand01() - 0.5f) * 0.1f);
		spawn_drop(v3add(sh, o), vel, 0.02f + 0.02f * frand01());
	}
	{
		float gy;
		V3 gn, q = v3(sh.x, v->pos.y, sh.z);
		if (ground_below(q, &gy, &gn)) spawn_decal(v3(q.x, gy, q.z), gn, 0.35f, 0.7f, 0.2f);
	}
	sfx_play(SFX_SPLAT, vi == 0 ? NULL : &v->pos, 0.8f, 1.05f + 0.10f * frand01());
	if (vi == 0) {
		g_hurt = fmaxf(g_hurt, 0.6f);
		g_shake = fmaxf(g_shake, 0.8f);
		g_splat = fmaxf(g_splat, 0.7f);
		set_msg(s == 0 ? "YOUR LEFT ARM WAS RIPPED OFF!" : "YOUR RIGHT ARM WAS RIPPED OFF!", 150);
	} else {
		g_shake = fmaxf(g_shake, 0.3f);
	}
}

/* every step for an actor that lost an arm: that arm just hangs as a stump at the shoulder and does nothing */
static void arm_stump(Actor *a, int h)
{
	Hand *hd = &a->hand[h];
	if (hd->held >= 0) release_hand(a, h);
	hd->L = v3(0, 0, 0);
	hd->Lv = v3(0, 0, 0);
	hd->vrel = v3(0, 0, 0);
	hd->launch = v3(0, 0, 0);
	hd->cmdHeld = v3(0, 0, 0);
	hd->H = shoulder_pos(a, h);
	hd->anchor = hd->H;
	hd->elbow = hd->H;
	hd->contact = hd->wasContact = hd->pushing = hd->grabbed = hd->engaged = hd->wasEngaged = false;
}

/* the monster pulled arm(s) off a held person (this is the monster's own game doing it) */
static void rip_arms(int vi, int by, int mask, V3 away)
{
	Actor *v = &g_act[vi];
	Actor *m = &g_act[by];
	for (int s = 0; s < 2; s++) {
		if (!((mask >> s) & 1) || v->armOff[s]) continue;
		V3 at = shoulder_pos(v, s);
		for (int h = 0; h < 2; h++)
			if (m->hand[h].held == vi && m->hand[h].part == PART_ARML + s) at = m->hand[h].H;
		arm_off(vi, s, at, away);
		v->armGrace[s] = 1.5f;
	}
	v->throwVel = v3(0, 0, 0);                         /* letting go of the arm must not throw the person */
	for (int h = 0; h < 2; h++) {
		if (m->hand[h].held != vi || m->hand[h].part < PART_ARML) continue;
		if ((mask >> (m->hand[h].part - PART_ARML)) & 1) release_hand(m, h);
	}
	v->tear = 0.0f;
	v->tearBase = 1e9f;
	v->injured = false;
	m->gore = 14.0f;                                    /* the monster's hands stay bloody for a while */
}

/* once per step: the stumps of ripped-off arms keep dripping for a few seconds (and the online "ignore" timers run down) */
static void arms_bleed(void)
{
	for (int e = 0; e < NUM_ACTORS; e++) {
		Actor *a = &g_act[e];
		for (int s = 0; s < 2; s++) if (a->armGrace[s] > 0.0f) a->armGrace[s] -= DT;
		if (!a->alive || a->bleed <= 0.0f) continue;
		a->bleed -= DT;
		if (g_quality >= 2) continue;
		for (int s = 0; s < 2; s++) {
			if (!a->armOff[s] || frand01() > (a->bleed > 4.0f ? 0.25f : 0.08f)) continue;
			V3 out = yaw_rot(v3(s == 0 ? -1.0f : 1.0f, 0.0f, 0.0f), a->yaw);
			V3 vel = v3(out.x + (frand01() - 0.5f) * 0.8f, 0.3f + frand01() * 0.8f, out.z + (frand01() - 0.5f) * 0.8f);
			spawn_drop(shoulder_pos(a, s), vel, 0.02f);
		}
	}
}

/* a bot monster decides, when it catches somebody, what it wants to tear off */
static void bot_plan(Actor *b, const Actor *v)
{
	int r = rand() % 100;
	b->ripPlan = (r < 40) ? 0 : ((r < 75) ? 1 : 2);
	b->ripArm = v->armOff[0] ? 1 : (v->armOff[1] ? 0 : (rand() & 1));
	if (b->ripPlan == 2 && v->armOff[0] && v->armOff[1]) b->ripPlan = 0;
}

static int bot_part(const Actor *b, int h, const Actor *v)
{
	if (h == 0) {
		if (b->ripPlan == 1) return PART_HEAD;
		if (b->ripPlan == 2 && !v->armOff[b->ripArm]) return PART_ARML + b->ripArm;
	}
	return PART_BODY;
}

/* A HEAD in one hand, something else in the other, pulled apart: the head comes off.  Returns false when this
 * rip is not a head rip (then rip_actor tears the body in half instead). */
static bool rip_head_split(int vi, int by, V3 away)
{
	const Actor *m = &g_act[by];
	Actor *v = &g_act[vi];
	int pl = (m->hand[0].held == vi) ? m->hand[0].part : PART_BODY;
	int pr = (m->hand[1].held == vi) ? m->hand[1].part : PART_BODY;
	int ak;
	if (rip_kind(pl, pr, &ak) != RIP_HEAD) return false;
	int hh = (pl == PART_HEAD) ? 0 : 1;                 /* the hand that holds the head */
	V3 hHead = m->hand[hh].H, hBody = m->hand[1 - hh].H;
	V3 u = v3sub(hHead, hBody);
	u = (v3len(u) > 0.2f) ? v3norm(u) : v3(0, 1, 0);    /* from the body toward the head */
	V3 hint = v3sub(m->pos, v->pos);
	hint.y = 0.0f;
	hint = (v3len(hint) > 0.05f) ? v3norm(hint) : yaw_rot(v3(0, 0, -1), v->yaw);
	g_goreForm = mdl_char(v);
	Half *hd = spawn_half(v3add(hHead, v3mul(u, 0.04f)), u, hint, v->skin, 2, by, hh);
	hd->hat = v->hat;
	hd->face = v->face;
	Half *bd = spawn_half(v3sub(hBody, v3mul(u, 0.10f)), u, hint, v->skin, 3, by, 1 - hh);
	bd->armsOff = (v->armOff[0] ? 1 : 0) | (v->armOff[1] ? 2 : 0);
	rip_apart(v3mul(v3add(hHead, hBody), 0.5f), away, v->skin, false);
	V3 neck = v3add(hBody, v3mul(u, 0.10f));
	for (int i = 0; i < 24; i++) {                      /* the neck sprays */
		V3 vel = v3add(v3mul(u, 2.0f + 3.0f * frand01()), v3((frand01() - 0.5f) * 2.2f, frand01() * 1.5f, (frand01() - 0.5f) * 2.2f));
		spawn_drop(neck, vel, 0.02f + 0.02f * frand01());
	}
	g_act[by].gore = 14.0f;
	return true;
}

static void rip_actor(int vi, int by, V3 away)
{
	Actor *v = &g_act[vi];
	if (!v->alive) return;
	g_goreForm = mdl_char(v);
	sfx_play(SFX_SPLAT, vi == 0 ? NULL : &v->pos, 1.0f, 0.95f + 0.10f * frand01());
	if (!rip_head_split(vi, by, away)) { /* the body tears in two: each half stays in one of the monster's hands for a moment */
		const Actor *m = &g_act[by];
		V3 ha = m->hand[0].H, hb = m->hand[1].H;
		V3 u = v3sub(ha, hb);
		u = (v3len(u) > 0.2f) ? v3norm(u) : yaw_rot(v3(-1, 0, 0), m->yaw);
		V3 hint = v3sub(m->pos, v->pos);
		hint.y = 0.0f;
		hint = (v3len(hint) > 0.05f) ? v3norm(hint) : yaw_rot(v3(0, 0, -1), v->yaw);
		spawn_half(v3sub(ha, v3mul(u, 0.18f)), u, hint, v->skin, 0, by, 0);
		spawn_half(v3add(hb, v3mul(u, 0.12f)), u, hint, v->skin, 1, by, 1);
		rip_apart(v3mul(v3add(ha, hb), 0.5f), away, v->skin, true);
		g_act[by].gore = 14.0f;                  /* the monster's hands stay bloody for a while */
	}
	v->alive = false;
	v->holder = -1;
	for (int e = 0; e < NUM_ACTORS; e++)
		for (int h = 0; h < 2; h++) {
			if (g_act[e].hand[h].held == vi) g_act[e].hand[h].held = -1;
			if (e == vi) g_act[e].hand[h].grabbed = false;
		}
	g_shake = fmaxf(g_shake, 0.7f);
	if (vi == 0) {
		g_hurt = 1.0f;
		g_shake = 0.9f;
		g_deadT = 0.0f;
		g_catcher = by;
	}
}

/* ---------------------------------------------------------------------------
 *  THE VOID GORILLA'S HAMMER.  The VOID GORILLA (Gilla Pass tier 10) can be worn any time.  When it is the MONSTER it carries a big
 *  hammer in its RIGHT hand: swing the hand fast so the hammer head hits a runner and they are smashed (they die).
 *  The monster's own game decides the hit and tells the server with the normal rip message, so the server needs no change.
 *  (That hand can not grab runners any more - the left hand still can.)
 * ------------------------------------------------------------------------- */
#define HAMMER_REACH      0.85f     /* grip to the middle of the hammer head (m)                    */
#define HAMMER_HIT_R      0.34f     /* how close the head must get to a runner's body centre        */
#define HAMMER_MIN_SPEED  3.0f      /* slower than this (m/s, head speed): nothing happens           */
#define HAMMER_KILL_SPEED 8.0f      /* this fast or faster: the runner is smashed dead in one hit     */
#define HAMMER_DEAD_DMG   2.0f      /* in between: every hit adds damage (more the faster), this much = dead */

static bool has_hammer(const Actor *a) { return a->alive && a->monster && a->mform && !a->armOff[1]; }

static V3 hammer_dir(const Actor *a)                 /* the way the right forearm points = the way the hammer points */
{
	V3 d = v3sub(a->hand[1].H, a->hand[1].elbow);
	if (v3len(d) < 0.05f) d = yaw_rot(v3(0, 0, -1), a->yaw);
	return v3norm(d);
}

static V3 hammer_head_pos(const Actor *a) { return v3add(a->hand[1].H, v3mul(hammer_dir(a), HAMMER_REACH)); }

/* somebody is smashed flat: a burst of meat and blood and a big pool under them (a rip without the two halves) */
static void smash_actor(int vi, int by, V3 dir)
{
	Actor *v = &g_act[vi];
	if (!v->alive) return;
	g_goreForm = mdl_char(v);
	V3 c = v->pos;
	V3 away = v3(dir.x, 0.0f, dir.z);
	away = (v3len(away) > 0.05f) ? v3norm(away) : v3(0, 0, 1);
	sfx_play(SFX_THUD, vi == 0 ? NULL : &c, 1.0f, 0.7f);
	sfx_play(SFX_SPLAT, vi == 0 ? NULL : &c, 1.0f, 0.85f + 0.10f * frand01());
	rip_apart(c, away, v->skin, true);
	{
		float gy;
		V3 gn;
		if (ground_below(c, &gy, &gn)) spawn_decal(v3(c.x, gy, c.z), gn, 0.7f, 1.9f, 0.45f);
	}
	v->alive = false;
	v->holder = -1;
	for (int e = 0; e < NUM_ACTORS; e++)
		for (int h = 0; h < 2; h++) {
			if (g_act[e].hand[h].held == vi) g_act[e].hand[h].held = -1;
			if (e == vi) g_act[e].hand[h].grabbed = false;
		}
	g_shake = fmaxf(g_shake, 0.8f);
	if (vi == 0) {
		g_hurt = 1.0f;
		g_shake = 0.9f;
		g_deadT = 0.0f;
		g_catcher = by;
	}
	g_act[by].gore = 14.0f;
	g_act[by].hamBlood = 25.0f;                        /* everybody sees the bloody hammer */
}

/* blood, a thud and a wet smack where somebody got hit by the hammer (everybody sees and hears this) */
static void hit_fx(V3 c, V3 dir, bool self)
{
	for (int i = 0; i < 10; i++) {
		V3 v = v3(dir.x * 2.0f + (frand01() - 0.5f) * 3.0f, 1.0f + frand01() * 2.0f, dir.z * 2.0f + (frand01() - 0.5f) * 3.0f);
		spawn_drop(v3add(c, v3(0.0f, 0.2f, 0.0f)), v, 0.02f + 0.015f * frand01());
	}
	{
		float gy;
		V3 gn, q = v3(c.x + (frand01() - 0.5f) * 0.6f, c.y, c.z + (frand01() - 0.5f) * 0.6f);
		if (ground_below(q, &gy, &gn)) spawn_decal(v3(q.x, gy, q.z), gn, 0.25f + 0.2f * frand01(), 0.0f, 0.0f);
	}
	sfx_play(SFX_THUD, self ? NULL : &c, 0.7f, 0.85f + 0.20f * frand01());
	sfx_play(SFX_SPLAT, self ? NULL : &c, 0.45f, 1.30f);
}

/* a hammer hit that does not kill: the face gets more and more mushed (a->dmg: 0 fine .. 2 = dead) */
static void hammer_hurt(int vi, V3 dir, float add)
{
	Actor *v = &g_act[vi];
	if (!v->alive) return;
	v->dmg = fminf(v->dmg + add, HAMMER_DEAD_DMG);
	hit_fx(v->pos, dir, vi == 0);
	g_shake = fmaxf(g_shake, 0.4f);
	if (vi == 0) {
		g_hurt = fmaxf(g_hurt, 0.5f);
		g_splat = fmaxf(g_splat, 0.6f);
		g_shake = fmaxf(g_shake, 0.6f);
	} else if (!g_online) {
		v->stun = fmaxf(v->stun, 0.45f);                 /* a bot is dazed for a moment */
	}
}

/* once per step for every actor: is the hammer hitting somebody? (only the monster's own game decides) */
static void hammer_step(int e)
{
	Actor *a = &g_act[e];
	if (!has_hammer(a)) { a->hamInit = false; return; }
	V3 hp = hammer_head_pos(a);
	V3 vel = a->hamInit ? v3mul(v3sub(hp, a->hamPrev), 1.0f / DT) : v3(0, 0, 0);
	a->hamPrev = hp;
	a->hamInit = true;
	if (a->hamCool > 0.0f) a->hamCool -= DT;
	if (a->hamFx > 0.0f) a->hamFx -= DT;
	{                                                    /* a hard swing into a wall or the floor: everybody close hears (and the swinger feels) it */
		float sp = v3len(vel);
		if (a->hamFx <= 0.0f && sp > 4.5f && sfx_surface_at(hp, 0.22f) >= 0) {
			float vol = clampf(0.30f + sp * 0.07f, 0.30f, 1.0f);
			a->hamFx = 0.35f;
			sfx_play(SFX_THUD, e == 0 ? NULL : &hp, vol, 0.7f);
			sfx_hit_at(hp, 0.22f, vol, e);
			if (e == 0) g_shake = fmaxf(g_shake, 0.25f);
		}
	}
	if (a->hamBlood > 0.0f) {                            /* a bloody hammer drips */
		a->hamBlood -= DT;
		if (g_quality < 2 && frand01() < 0.06f) spawn_drop(hp, v3(0.0f, -0.3f, 0.0f), 0.02f);
	}
	if (e != 0 || g_phase != PH_RUNNING || a->hamCool > 0.0f) return;
	for (int i = 1; i < NUM_ACTORS; i++) {
		Actor *v = &g_act[i];
		if (!v->alive || v->monster || v->holder == e) continue;
		if (v3len(v3sub(v->pos, hp)) > HAMMER_HIT_R + BODY_R * 0.6f) continue;
		const float hs = v3len(v3sub(vel, v->vel));       /* how hard the hammer meets them */
		if (hs < HAMMER_MIN_SPEED) continue;              /* too slow: nothing */
		if (!los(hp, v->pos)) continue;
		const float add = 0.40f + 0.40f * clampf((hs - HAMMER_MIN_SPEED) / (HAMMER_KILL_SPEED - HAMMER_MIN_SPEED), 0.0f, 1.0f);
		a->hamCool = 0.5f;
		if (hs >= HAMMER_KILL_SPEED || v->dmg + add >= HAMMER_DEAD_DMG) {                 /* fast enough (or already battered): smashed dead */
			smash_actor(i, e, vel);
			if (g_online) net_send_smash(i);             /* the others see the smash, not a rip */
			if (g_zone != 3) { wallet_add(COINS_KILL); pass_xp(XP_KILL); }
		} else {                                         /* a weaker hit: hurt, the face gets mushed */
			V3 away = v3sub(v->pos, a->pos);
			away.y = 0.0f;
			away = (v3len(away) > 0.05f) ? v3norm(away) : v3(0, 0, 1);
			hammer_hurt(i, away, add);
			if (g_online) net_send_hurt(i, add);
		}
		break;
	}
}

/* ---- arm helpers ---- */
/* critically-damped smoothing (acceleration limited, no overshoot) */
static V3 smooth_damp(V3 cur, V3 target, V3 *vel, float smoothTime, float maxSpeed, float dt)
{
	float omega = 2.0f / smoothTime, x = omega * dt;
	float ex = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
	V3 orig = target;
	V3 change = v3clamp(v3sub(cur, target), maxSpeed * smoothTime);
	target = v3sub(cur, change);
	V3 temp = v3mul(v3add(*vel, v3mul(change, omega)), dt);
	*vel = v3mul(v3sub(*vel, v3mul(temp, omega)), ex);
	V3 out = v3add(target, v3mul(v3add(change, temp), ex));
	if (v3dot(v3sub(orig, cur), v3sub(out, orig)) > 0.0f) { out = orig; *vel = v3(0, 0, 0); }
	return out;
}

/* Two-bone arm: where the elbow sits for a shoulder S and a hand H.  The bend
 * direction is smoothed so the elbow never flicks. */
static V3 arm_elbow(Actor *a, int h, V3 S, V3 H)
{
	float seg = a->reach * 0.5f;                      /* upper arm = forearm length */
	V3 d = v3sub(H, S);
	float dist = v3len(d);
	if (dist >= 1.998f * seg) return v3mul(v3add(S, H), 0.5f);          /* fully straight */
	V3 fwd = yaw_rot(v3(0, 0, -1), a->yaw);
	V3 axis = (dist > 1e-4f) ? v3mul(d, 1.0f / dist) : fwd;
	float side = (h == 0) ? -1.0f : 1.0f;
	V3 out = yaw_rot(v3(side, 0, 0), a->yaw);
	V3 pole = v3add(v3add(v3mul(out, 0.55f), v3(0, -1.0f, 0)), yaw_rot(v3(0, 0, -0.35f), a->yaw));
	float k = clampf(dist / 0.12f, 0.0f, 1.0f);
	V3 planeAxis = v3norm(v3add(v3mul(axis, k), v3mul(fwd, 1.0f - k)));
	V3 perp = v3sub(pole, v3mul(planeAxis, v3dot(pole, planeAxis)));
	perp = v3sub(perp, v3mul(axis, v3dot(perp, axis)));
	if (v3len(perp) < 0.05f) perp = v3sub(out, v3mul(axis, v3dot(out, axis)));
	perp = v3norm(perp);
	Hand *hd = &a->hand[h];
	if (v3dot(hd->perp, hd->perp) < 0.25f) {
		hd->perp = perp;
	} else {
		V3 pm = v3add(v3mul(hd->perp, 0.7f), v3mul(perp, 0.3f));
		pm = v3sub(pm, v3mul(axis, v3dot(pm, axis)));
		if (v3len(pm) > 0.05f) perp = v3norm(pm);
		hd->perp = perp;
	}
	float half = 0.5f * dist;
	float hgt = sqrtf(fmaxf(seg * seg - half * half, 0.0f));
	return v3add(v3add(S, v3mul(axis, half)), v3mul(perp, hgt));
}

/* Move a hand toward its target in small steps so it can never tunnel
 * through geometry.  Returns true if it touched something. */
static bool move_hand(V3 *H, V3 target, V3 *nOut)
{
	V3 delta = v3sub(target, *H);
	float len = v3len(delta);
	int steps = (int)ceilf(len / 0.05f);
	if (steps < 1) steps = 1;
	if (steps > 24) steps = 24;
	V3 stepv = v3mul(delta, 1.0f / (float)steps);
	bool contact = false;
	for (int i = 0; i < steps; i++) {
		*H = v3add(*H, stepv);
		V3 n;
		if (resolve_sphere(H, HAND_R, &n)) { contact = true; *nOut = n; }
	}
	{
		V3 n;
		if (resolve_sphere(H, HAND_R, &n)) { contact = true; *nOut = n; }
	}
	return contact;
}

/* a thrown actor has landed (or run out of flight time): bot runners are briefly dazed */
static void end_flight(Actor *a)
{
	a->fly = 0.0f;
	a->stun = fmaxf(a->stun, THROW_DAZE_T);
}

static void body_collide(Actor *a, bool friction)
{
	bool onSurface = false;
	float hardest = 0.0f;
	const float bounce = (a->fly > 0.0f) ? 1.0f + THROW_BOUNCE : 1.0f;   /* thrown = bouncy ball */
	for (int it = 0; it < 4; it++) {
		bool any = false;
		const short *lst; int ln = grid_list(a->pos, &lst);
		for (int li = 0; li < ln; li++) {
			V3 n; float pen;
			if (sphere_vs_solid(&g_solids[lst[li]], a->pos, BODY_R, &n, &pen)) {
				a->pos = v3add(a->pos, v3mul(n, pen));
				float vn = v3dot(a->vel, n);
				if (vn < 0.0f) { if (-vn > hardest) hardest = -vn; a->vel = v3sub(a->vel, v3mul(n, vn * bounce)); }
				if (n.y > 0.6f) onSurface = true;    /* standing / lying on something */
				any = true;
			}
		}
		if (!any) break;
	}
	a->ground = onSurface;
	if (hardest > SFX_BODY_MIN) sfx_body_impact(a, hardest);
	if (a->fly > 0.0f && onSurface && a->fly < THROW_FLY_T - 0.25f && v3len(a->vel) < 2.0f)
		end_flight(a);                              /* came to rest on the floor */
	if (onSurface && friction) {                    /* ground friction: once per frame */
		float f = clampf(1.0f - BODY_FLOOR_FRICTION * DT, 0.0f, 1.0f);
		a->vel.x *= f; a->vel.z *= f;
	}
}

static void place_actor_pos(int e, V3 pos)
{
	Actor *a = &g_act[e];
	a->pos = pos;
	a->vel = v3(0, 0, 0);
	a->holder = -1; a->tear = 0.0f; a->tearBase = 1e9f; a->injured = false; a->stun = 0.0f;
	a->fly = 0.0f; a->heldFor = 0.0f; a->throwVel = v3(0, 0, 0); a->stretch = 1.0f;
	a->stuckT = 0.0f; a->stuckPos = a->pos;
	float reach = (e == 0) ? ARM_REACH * st_reach() : ARM_REACH;
	for (int h = 0; h < 2; h++) {
		Hand *hd = &a->hand[h];
		memset(hd, 0, sizeof(*hd));
		hd->n = v3(0, 1, 0);
		hd->held = -1;
		if (e == 0) {
			hd->y = eff_autoReset() ? READY_Y : 0.0f;
		} else {
			hd->y = -0.55f;
			hd->L = v3((h == 0 ? -0.2f : 0.2f) * reach, -0.4f * reach, 0.1f * reach);
			hd->cmdHeld = hd->L;
		}
		hd->H = shoulder_pos(a, h);
		hd->anchor = hd->H;
	}
	for (int i = 0; i < NUM_ACTORS; i++)
		for (int h = 0; h < 2; h++)
			if (g_act[i].hand[h].held == e) g_act[i].hand[h].held = -1;
}

static void place_actor(int e, int node)
{
	V3 p = node_pos(node);
	place_actor_pos(e, v3(p.x, p.y + 0.9f, p.z));
}

/* One fixed 1/60 s simulation step for one actor.  dyaw/dpitch = look change (radians). */
static void actor_step(int e, const GameInput *in0, float dyaw, float dpitch)
{
	Actor *a = &g_act[e];
	const float dt = DT;
	a->reach = (e == 0) ? ARM_REACH * st_reach() : ARM_REACH;
	a->aspeed = (e == 0) ? st_armSpeed() : 1.0f;
	const float reach = a->reach;
	const float vmax = HAND_MAX_SPEED * a->aspeed;
	const float yrate = Y_RATE * a->aspeed;
	const bool autoReset = (e == 0) && eff_autoReset();
	for (int h = 0; h < 2; h++) if (a->armOff[h]) arm_stump(a, h);      /* a ripped-off arm: nothing to use any more */

	a->yaw = wrap_pi(a->yaw + dyaw);
	a->pitch = clampf(a->pitch + dpitch, -1.50f, 1.50f);
	GameInput gin = *in0;                         /* a walking player = a body that walks exactly like the bots */
	if (gin.walker && a->armOff[0] && a->armOff[1]) { gin.wx = 0.0f; gin.wz = 0.0f; }   /* no arms at all: no walking, only jumping */
	if (gin.walker) {
		float wspd = a->monster ? WALK_MONSTER_SPEED : WALK_RUN_SPEED;   /* the SAME for every walking style */
		V3 w = yaw_rot(v3(gin.wx, 0.0f, gin.wz), a->yaw);
		gin.kin = true;
		gin.mx = w.x * wspd;
		gin.mz = w.z * wspd;
	}
	const GameInput *in = &gin;
	if (a->stun > 0.0f) a->stun -= dt;
	if (a->gore > 0.0f) a->gore -= dt;
	if (a->jumpT > 0.0f) a->jumpT -= dt;
	if (a->holder < 0 && a->stretch != 1.0f) a->stretch += (1.0f - a->stretch) * 0.25f;   /* a body springs back once it is let go */
	if (a->fly > 0.0f) {                                    /* thrown: flight timer */
		a->fly -= dt;
		if (a->fly <= 0.0f) end_flight(a);
	}

	/* 1) Arms: the stick/touch position is a TARGET inside the reach sphere.  Tiny
	 *    changes are ignored and the arm glides to the target (smoothed). */
	for (int h = 0; h < 2; h++) {
		Hand *hd = &a->hand[h];
		if (a->armOff[h]) continue;
		{
			if (in->useY) {
				hd->y += clampf(in->yset[h] - hd->y, -yrate * dt, yrate * dt);
			} else if (autoReset) {
				float yt = (in->ydir[h] != 0) ? (float)in->ydir[h] : READY_Y;
				hd->y += clampf(yt - hd->y, -yrate * dt, yrate * dt);
			} else {
				hd->y = clampf(hd->y + (float)in->ydir[h] * yrate * dt, -1.0f, 1.0f);
			}
		}
		V3 cmd = v3clamp(v3(in->sx[h] * reach, hd->y * reach, in->sz[h] * reach), reach);
		if (v3len(v3sub(cmd, hd->cmdHeld)) < ARM_GATE * reach) cmd = hd->cmdHeld; else hd->cmdHeld = cmd;
		V3 newL = smooth_damp(hd->L, cmd, &hd->Lv, ARM_SMOOTH_T, vmax, dt);
		hd->vrel = yaw_rot(v3mul(v3sub(newL, hd->L), 1.0f / dt), a->yaw);   /* velocity relative to the body */
		hd->L = newL;
	}

	/* 2) Hands move to where the arms want them but cannot enter solid geometry.
	 *    A hand that is gripping a surface stays locked on its anchor. */
	for (int h = 0; h < 2; h++) {
		Hand *hd = &a->hand[h];
		if (a->armOff[h]) continue;
		hd->wasContact = hd->contact;
		if (hd->grabbed) {
			hd->H = hd->anchor;
			hd->contact = true;
		} else {
			V3 target = v3add(shoulder_pos(a, h), yaw_rot(hd->L, a->yaw));
			V3 n = hd->n;
			hd->contact = move_hand(&hd->H, target, &n);
			hd->n = n;
			V3 sh = shoulder_pos(a, h);                          /* a hand left stranded behind a corner: bring it home */
			if (v3len(v3sub(hd->H, sh)) > reach * 1.3f) {
				hd->H = v3add(sh, v3mul(v3norm(v3sub(target, sh)), 0.15f));
				resolve_sphere(&hd->H, HAND_R, NULL);
				hd->contact = false;
			}
			if (hd->contact && !hd->wasContact) sfx_hand_hit(e, hd->H, -v3dot(hd->vrel, n));
			if (e == 0 && hd->contact && !hd->wasContact) {        /* hard-slap vignette */
				float vin = -v3dot(hd->vrel, n);
				if (vin > 3.5f) g_slap = fmaxf(g_slap, clampf(0.25f + (vin - 3.5f) / 9.0f, 0.25f, 1.0f));
			}
		}
	}

	/* 3) Grabbing.  Monster: grab a runner within reach of the hand and keep holding
	 *    (holding is harmless).  Everyone: hang on a touched surface. */
	for (int h = 0; h < 2; h++) {
		Hand *hd = &a->hand[h];
		if (a->armOff[h]) continue;
		bool wants = in->grabA || in->grabH[h];
		if (hd->held >= 0) {
			if (!g_act[hd->held].alive || !wants || !a->monster) release_hand(a, h);
		} else if (wants && a->monster && g_phase == PH_RUNNING && a->stun <= 0.0f) {
			int best = -1;
			float bd = MONSTER_GRAB_R;
			for (int i = 0; i < NUM_ACTORS; i++) {
				Actor *v = &g_act[i];
				if (i == e || !v->alive || v->monster) continue;
				if (v->holder >= 0 && v->holder != e) continue;
				if (in->kin && a->hand[1 - h].held >= 0 && a->hand[1 - h].held != i) continue;   /* bots: both hands on ONE victim */
				float dd = v3len(v3sub(v->pos, hd->H));
				if (dd < bd && los(hd->H, v->pos)) { bd = dd; best = i; }
			}
			if (best >= 0) {
				Actor *vv = &g_act[best];
				if (vv->holder != e) { vv->fly = 0.0f; vv->heldFor = 0.0f; vv->throwVel = v3(0, 0, 0); }   /* a new catch (a 2nd hand on the same runner keeps its hold) */
				hd->held = best;
				vv->holder = e;
				if (e == 0) hd->part = rip_sel_part(h);                       /* what you picked on the bottom screen decides what tears */
				else {                                                         /* a bot decides what it wants to tear off when it makes the catch */
					if (a->hand[1 - h].held != best) bot_plan(a, vv);
					hd->part = bot_part(a, h, vv);
				}
			}
		}
		if (!wants || hd->held >= 0 || (e == 0 && g_partHeld[h])) hd->grabbed = false;
		else if (!hd->grabbed && hd->contact && !in->kin && !(e == 0 && (ball_near_hand(hd->H) || part_near_hand(hd->H)))) { hd->grabbed = true; hd->anchor = hd->H; }   /* bots never hang on walls */
	}

	/* 3b) Drag what we hold along with the hands.  Holding with BOTH hands and then
	 *     pulling them apart tears the victim in two - that is the only way to rip. */
	for (int h = 0; h < 2; h++) {
		Hand *hd = &a->hand[h];
		int vi = hd->held;
		if (vi < 0) continue;
		Actor *v = &g_act[vi];
		if (e == 0) hd->part = rip_sel_part(h);                       /* you can change the choice while you hold them */
		bool both = (a->hand[1 - h].held == vi);
		if (both && h == 1) continue;                       /* handled once, by hand 0 */
		V3 target = both ? v3mul(v3add(a->hand[0].H, a->hand[1].H), 0.5f) : hd->H;
		target = v3add(target, yaw_rot(v3(0, 0, -0.30f), a->yaw));   /* hold them 30 cm back toward the chest (fixed to the facing, so a big swing past the body can never flip it) */
		V3 oldPos = v->pos;
		v->pos = v3add(v->pos, v3mul(v3sub(target, v->pos), 0.5f));
		resolve_sphere(&v->pos, BODY_R, NULL);
		v->vel = v3(0, 0, 0);
		v->heldFor += dt;
		if (v->heldFor > THROW_SETTLE_T) {                         /* how fast are they being swung around? */
			V3 dv = v3mul(v3sub(v->pos, oldPos), 1.0f / dt);
			v->throwVel = v3add(v->throwVel, v3mul(v3sub(dv, v->throwVel), THROW_SMOOTH));
		} else {
			v->throwVel = v3(0, 0, 0);                             /* ignore the snap to the hand */
		}
		g_shake = fmaxf(g_shake, 0.08f);
		if (both) {
			float sep = v3len(v3sub(a->hand[0].H, a->hand[1].H));
			if (v->tearBase > 1e8f) v->tearBase = sep; else v->tearBase = fminf(v->tearBase, sep);
			v->stretch += (clampf(1.0f + 1.55f * (sep - v->tearBase), 1.0f, 3.4f) - v->stretch) * 0.35f;   /* holding is normal; pulling the hands apart stretches the body out between them */
			float need = fminf(v->tearBase + RIP_PULL, RIP_MAX_SEP) - v->tearBase;   /* spread needed from the closest spacing */
			float prog = clampf((sep - v->tearBase - 0.2f) / fmaxf(need - 0.2f, 0.3f), 0.0f, 1.0f);
			v->tear += (prog - v->tear) * 0.35f;
			if (prog > 0.0f) g_shake = fmaxf(g_shake, 0.12f + 0.4f * prog);
			if (!v->injured && prog >= 0.5f) {
				v->injured = true;
				spawn_gib(v3add(v->pos, v3(0, 0.3f, 0)), v3(frand01() * 3.0f - 1.5f, 3.0f, frand01() * 3.0f - 1.5f), 0.07f, v->skin, 2);
				for (int q = 0; q < 6; q++) spawn_drop(v3add(v->pos, v3(0, 0.2f, 0)), v3((frand01() - 0.5f) * 3.0f, 1.0f + frand01() * 2.0f, (frand01() - 0.5f) * 3.0f), 0.02f);
			}
			if (prog >= 1.0f) {
				V3 away = v3norm(v3sub(v->pos, a->pos));
				int ak, kind = rip_kind(a->hand[0].part, a->hand[1].part, &ak);
				if (kind == RIP_ARMS && (ak & ~((v->armOff[0] ? 1 : 0) | (v->armOff[1] ? 2 : 0))) == 0) kind = (e == 0) ? -1 : RIP_HALVES;   /* those arms are gone already: for you nothing tears (pick another rip) */
				if (kind < 0) {
					/* you chose an arm they no longer have: nothing happens, they are NOT killed */
				} else if (kind == RIP_ARMS) {                           /* an arm (or two) comes off, the person lives on */
					rip_arms(vi, e, ak, away);
					if (g_online && e == 0) net_send_arm_rip(vi, ak);
					if (e == 0 && g_zone != 3) pass_xp(XP_ARM);
					a->stun = 0.5f;
				} else {                                                 /* the head comes off, or the body tears in half */
					rip_actor(vi, e, away);
					if (g_online && e == 0) net_send_rip(vi);
					if (e == 0 && g_zone != 3) { wallet_add(COINS_KILL); pass_xp(XP_KILL); }
					a->stun = 0.8f;
				}
			}
		} else {
			v->tearBase = 1e9f;
			v->tear *= 0.9f;
			v->stretch += (1.0f - v->stretch) * 0.2f;
		}
	}

	/* 4) Which hands are acting on the body */
	for (int h = 0; h < 2; h++) {
		Hand *hd = &a->hand[h];
		hd->pushing = hd->contact && !hd->grabbed && (v3dot(hd->vrel, hd->n) <= PUSH_TOLERANCE);
		hd->wasEngaged = hd->engaged;
		hd->engaged = hd->pushing || hd->grabbed;
	}

	/* X = JUMP: only from a floor-like surface, never while held, thrown or stunned */
	if (in->jump && a->ground && a->holder < 0 && a->fly <= 0.0f && a->stun <= 0.0f && a->jumpT <= 0.0f) {
		a->vel.y = JUMP_SPEED;
		if (a->armOff[0] && a->armOff[1] && (!in->kin || in->walker)) {            /* no arms at all: all you can do is hop forward like a bean */
			V3 fw = yaw_rot(v3(0, 0, 1), a->yaw);
			a->vel.x += fw.x * 3.0f;
			a->vel.z += fw.z * 3.0f;
		}
		a->jumpT = JUMP_LOCK_T;
		a->ground = false;
	}

	if (a->holder >= 0) {                                   /* being held: the holder moves us */
		a->vel = v3(0, 0, 0);
		for (int h = 0; h < 2; h++) a->hand[h].launch = v3(0, 0, 0);
	} else if (in->kin) {
		/* 5-bot) Bots walk: the body is steered at the wanted ground speed (the arm gait is
		 *    just for show) so a bot can never get flung, stuck on a hand or stall mid-stride.
		 *    Gravity, walls, floors and ramps still work exactly like they do for you. */
		V3 v = a->vel;
		v.y -= GRAVITY * dt;
		if (a->fly <= 0.0f) {                              /* thrown bots are balls in the air: no walking */
			float k = 1.0f - expf(-dt / BOT_ACCEL_T);
			if (in->walker && !a->ground) k *= 0.12f;      /* a walking player has hardly any air control */
			v.x += (in->mx - v.x) * k;
			v.z += (in->mz - v.z) * k;
		}
		a->vel = v3clamp(v, MAX_BODY_SPEED);
		for (int h = 0; h < 2; h++) a->hand[h].launch = v3(0, 0, 0);
		a->pos = v3add(a->pos, v3mul(a->vel, dt));
		body_collide(a, a->fly > 0.0f);
	} else {
		/* 5) Body velocity.  Gravity always acts.  A hand hanging from a surface, pushing
		 *    on a floor-like surface, or pinched between two walls replaces the velocity with
		 *    the exact inverse of its own velocity.  One wall contact is a little sticky. */
		V3 v = a->vel;
		v.y -= GRAVITY * dt;
		const float jumpY = v.y;                 /* a fresh jump keeps its upward speed even if a hand touches the floor */
		int nEng = 0, nPush = 0;
		bool support = false;
		V3 acc = v3(0, 0, 0), nrm[2];
		for (int h = 0; h < 2; h++) {
			Hand *hd = &a->hand[h];
			if (!hd->engaged) continue;
			V3 inv = v3soft(v3mul(hd->vrel, -PUSH_GAIN), PUSH_MAX_SPEED);   /* a swing is soft-capped */
			acc = v3add(acc, inv);
			nEng++;
			V3 linv = inv;                                   /* take-off speed: walls give little push-off */
			if (!hd->grabbed && hd->n.y < SUPPORT_NY)
				linv = v3sub(inv, v3mul(hd->n, v3dot(inv, hd->n) * (1.0f - WALL_BOUNCE)));
			hd->launch = v3add(v3mul(hd->launch, LAUNCH_SMOOTH), v3mul(linv, 1.0f - LAUNCH_SMOOTH));
			if (hd->grabbed) {
				support = true;
			} else {
				if (hd->n.y >= SUPPORT_NY) support = true;
				nrm[nPush++] = hd->n;
			}
		}
		if (!support && nPush == 2 && v3dot(nrm[0], nrm[1]) < -0.5f) support = true;   /* pinch */
		if (nEng > 0) {
			if (support) {
				v = v3mul(acc, 1.0f / (float)nEng);
			} else {
				for (int h = 0; h < 2; h++) {
					Hand *hd = &a->hand[h];
					if (!hd->engaged) continue;
					V3 inv = v3soft(v3mul(hd->vrel, -PUSH_GAIN), PUSH_MAX_SPEED), n = hd->n;
					float vnI = v3dot(inv, n), vnF = v3dot(v, n);
					v = v3add(v, v3mul(n, (vnI * WALL_BOUNCE - vnF) * WALL_DRAG));      /* soft push-off */
					V3 vt = v3sub(v, v3mul(n, v3dot(v, n)));
					V3 it = v3sub(inv, v3mul(n, v3dot(inv, n)));
					v = v3add(v, v3mul(v3sub(it, vt), WALL_DRAG));                      /* drag along it */
				}
			}
		} else {
			V3 best = v3(0, 0, 0);
			bool released = false;
			for (int h = 0; h < 2; h++) {
				Hand *hd = &a->hand[h];
				if (hd->wasEngaged && !hd->engaged) {        /* let go: keep the speed it gave us */
					if (!released || v3len(hd->launch) > v3len(best)) best = hd->launch;
					released = true;
				}
			}
			if (released) {
				if (v3len(best) > v3len(v)) v = best;
			} else if (a->hand[0].contact || a->hand[1].contact) {   /* planted hand dragging: friction */
				float f = clampf(1.0f - PLANTED_FRICTION * dt, 0.0f, 1.0f);
				v.x *= f; v.z *= f;
			}
		}
		for (int h = 0; h < 2; h++)
			if (!a->hand[h].engaged) a->hand[h].launch = v3(0, 0, 0);
		if (a->jumpT > 0.0f) v.y = fmaxf(v.y, jumpY);
		a->vel = v3clamp(v, MAX_BODY_SPEED);

		/* 6) Integrate the body, keep it within arm's length of anchored hands,
		 *    then keep it out of solid objects */
		a->pos = v3add(a->pos, v3mul(a->vel, dt));
		for (int h = 0; h < 2; h++) {
			Hand *hd = &a->hand[h];
			if (!hd->grabbed) continue;
			V3 d = v3sub(hd->anchor, shoulder_pos(a, h));
			float dist = v3len(d), maxD = reach * 1.03f;
			if (dist > maxD) a->pos = v3add(a->pos, v3mul(d, 1.0f - maxD / dist));
		}
		body_collide(a, true);
	}

	/* 7) elbows + out-of-bounds safety */
	for (int h = 0; h < 2; h++) a->hand[h].elbow = arm_elbow(a, h, shoulder_pos(a, h), a->hand[h].H);
	hammer_step(e);
	if (a->pos.y < -12.0f || fabsf(a->pos.x) > 60.0f || fabsf(a->pos.z) > 60.0f) {
		for (int h = 0; h < 2; h++) release_hand(a, h);
		if (g_zone == 1) place_actor_pos(e, lobby_spawn(e));
		else if (g_zone == 2) place_actor_pos(e, school_spawn());
		else if (g_zone == 3) place_actor_pos(e, sandbox_spawn(0));
		else place_actor(e, e == 0 ? g_spawnNode : random_node());
	}
}

/* ---------------------------------------------------------------------------
 *  Bots.  A bot is driven by a virtual controller: it fills in a GameInput (hand
 *  X/Z, hand height, grab) and runs through actor_step() like a player does, so
 *  its arms, hands, grabbing, holding and ripping work like yours.  The body
 *  itself WALKS (the "kin" branch in actor_step) with a gorilla-style arm gait
 *  drawn on top, so a bot can never get flung, stuck on a hand or stall mid-stride.
 *
 *    RUNNERS  never stand around.  They always run for a cell the monster can not
 *             reach before them, and pick a new one as soon as it gets unsafe.
 *    MONSTER  always chases the closest runner (by path), lunges, holds, rips.
 * ------------------------------------------------------------------------- */
#define BOT_FLEE_SPEED    WALK_RUN_SPEED
#define BOT_MONSTER_SPEED WALK_MONSTER_SPEED
#define BOT_STANCE_Y      (-0.55f)  /* hand height while planted on the floor   */
#define BOT_LIFT_Y        (-0.36f)  /* hand height while swinging forward       */
#define BOT_SPREAD        0.22f     /* hands this far out from the shoulders    */
#define BOT_STROKE        0.42f     /* half length of one stroke (metres)       */
#define BOT_STROKE_FRAC   0.56f     /* share of the cycle a hand is planted     */
#define BOT_TURN_RATE     7.0f      /* rad/s                                    */
#define BOT_LUNGE_R       1.8f
#define BOT_SIGHT_R       8.0f      /* monster runs straight at a runner it sees */
#define BOT_HOLD_T        0.7f      /* hold a catch this long, then pull apart  */
#define BOT_HOLD_MAX      4.0f      /* ... and give up and let go after this long */

static int g_dmField[NNODE];        /* steps from the monster to every cell     */
static int g_dmNode = -1;

static void refresh_monster_field(void)
{
	int n = node_of(g_act[g_monster].pos);
	if (n != g_dmNode) { bfs(n, g_dmField); g_dmNode = n; }
}

static void bot_stance(GameInput *in, float z)
{
	for (int h = 0; h < 2; h++) {
		in->sx[h] = (h == 0 ? -BOT_SPREAD : BOT_SPREAD);
		in->sz[h] = z;
		in->yset[h] = BOT_STANCE_Y;
	}
}

/* Turns the bot toward `wish`, draws the arm gait for the speed it really walks at, and
 * returns how well it is lined up (1 = facing the way it wants to go, 0 = facing away). */
static float bot_gait(Actor *b, V3 wish, float speed, GameInput *in, float *dyaw)
{
	if (v3len(wish) < 0.01f || speed < 0.01f) { bot_stance(in, 0.1f); b->climb *= 0.9f; return 0.0f; }
	float want = atan2f(-wish.x, -wish.z);
	float diff = wrap_pi(want - b->yaw);
	float mt = BOT_TURN_RATE * DT;
	*dyaw = clampf(diff, -mt, mt);
	float rem = fabsf(wrap_pi(want - (b->yaw + *dyaw)));
	float align = clampf(1.0f - rem / 2.0f, 0.0f, 1.0f);
	float eff = speed * align;
	if (eff < 0.15f) { bot_stance(in, 0.1f); return align; }
	V3 dl = yaw_unrot(wish, b->yaw + *dyaw);                 /* wish in the body frame */
	float amp = BOT_STROKE / ARM_REACH;

	/* slope ahead (rise per metre along the wish direction): sweep the hands along it */
	float gy; V3 gn;
	float climbT = 0.0f;
	if (ground_below(v3add(b->pos, v3mul(wish, 0.5f)), &gy, &gn) && gn.y > 0.3f)
		climbT = clampf(-(gn.x * wish.x + gn.z * wish.z) / gn.y, -0.6f, 0.6f);
	b->climb += (climbT - b->climb) * 0.08f;
	float climb = b->climb;
	float liftD = (BOT_LIFT_Y - BOT_STANCE_Y) + 0.25f * fabsf(climb);

	float freq = eff * BOT_STROKE_FRAC / (2.0f * BOT_STROKE);
	b->phase += freq * DT;
	b->phase -= floorf(b->phase);
	for (int h = 0; h < 2; h++) {
		float ph = b->phase + 0.5f * (float)h;
		ph -= floorf(ph);
		float u, lift = 0.0f;
		if (ph < BOT_STROKE_FRAC) {                          /* planted: sweep back */
			u = 1.0f - 2.0f * ph / BOT_STROKE_FRAC;
		} else {                                             /* in the air: swing forward */
			float al = (ph - BOT_STROKE_FRAC) / (1.0f - BOT_STROKE_FRAC);
			u = -1.0f + 2.0f * al;
			if (al > 0.08f && al < 0.80f) lift = liftD;
		}
		in->sx[h] = (h == 0 ? -BOT_SPREAD : BOT_SPREAD) + dl.x * u * amp;
		in->sz[h] = dl.z * u * amp;
		in->yset[h] = BOT_STANCE_Y + climb * u * amp + lift;
	}
	return align;
}

/* where to walk next along the BFS field b->dist: aim down the corridor, not at corners */
static bool bot_path_wish(Actor *b, V3 *wish)
{
	int me = node_of(b->pos);
	if (b->dist[me] <= 0 || b->dist[me] >= 9999) return false;
	int nx = step_down(me, b->dist);
	if (nx == me) return false;
	V3 c = node_pos(me), n = node_pos(nx);
	V3 seg = v3sub(n, c); seg.y = 0.0f;
	float len = v3len(seg);
	V3 dir = (len > 1e-4f) ? v3mul(seg, 1.0f / len) : v3(0, 0, -1);
	V3 rel = v3sub(b->pos, c); rel.y = 0.0f;
	float t = clampf(v3dot(rel, dir) + 1.2f, 0.0f, len);
	V3 target = v3add(c, v3mul(dir, t));
	V3 w = v3sub(target, b->pos); w.y = 0.0f;
	if (v3len(w) < 0.05f) w = dir;
	*wish = v3norm(w);
	return true;
}

/* Runner: choose the cell to run to.  A cell is "safe" when the runner gets there well
 * before the monster (the monster is a bit faster, hence the 1.25).  Among safe cells it
 * prefers ones far from the monster, keeps its old pick unless something is clearly
 * better (no dithering), and never picks the cell it is already standing on. */
static void bot_pick_escape(Actor *b, int myNode)
{
	static int ds[NNODE];
	refresh_monster_field();
	bfs(myNode, ds);
	int best = myNode;
	float bs = -1e9f;
	for (int c = 0; c < NNODE; c++) {
		if (!g_nodeReach[c] || g_nodeRamp[c] || g_dmField[c] >= 9999 || ds[c] >= 9999) continue;
		float lead = (float)g_dmField[c] - 1.25f * (float)ds[c];
		float score = 2.0f * fminf(lead, 6.0f) + 0.5f * (float)g_dmField[c] + frand01() * 3.0f;
		if (lead < 1.0f) score -= 30.0f;                  /* the monster would get there first */
		if (ds[c] == 0)  score -= 40.0f;                  /* never just stand where I am (even when cornered: dodge) */
		if (c == b->goal) score += 4.0f;                  /* ...but keep the old pick unless another is clearly better */
		if (c == b->lastGoal) score -= 5.0f;              /* and don't ping-pong back to the last one */
		if (score > bs) { bs = score; best = c; }
	}
	if (best != b->goal) b->lastGoal = b->goal;
	b->selfPick = (best == myNode);
	b->goal = best;
	b->goalAge = 0.0f;
	bfs(best, b->dist);
}

/* Is the straight line a -> b (storey L) all over real floor?  Used so the monster only
 * cuts corners where there is ground, never across a gap in the atrium. */
static bool floor_clear(V3 a, V3 b, int L)
{
	float dx = b.x - a.x, dz = b.z - a.z;
	int n = (int)(sqrtf(dx * dx + dz * dz) / 0.6f) + 1;
	for (int i = 0; i <= n; i++) {
		float t = (float)i / (float)n;
		int cx = (int)floorf((a.x + dx * t) / CELL + (float)MAP_W * 0.5f);
		int cz = (int)floorf((a.z + dz * t) / CELL + (float)MAP_H * 0.5f);
		char ch = map_ch(L, cx, cz);
		if ((ch != '.' && ch != 'p') || g_nodeRamp[node_id(L, cx, cz)]) return false;
	}
	return true;
}

static void bot_think(int e, GameInput *in, float *dyaw)
{
	Actor *b = &g_act[e];
	memset(in, 0, sizeof(*in));
	*dyaw = 0.0f;
	in->useY = true;
	in->kin = true;
	bot_stance(in, 0.1f);
	if (!b->alive) return;

	if (b->holder >= 0 || b->fly > 0.0f) {                    /* caught or thrown: flail */
		for (int h = 0; h < 2; h++) {
			in->sx[h] = sinf(g_time * 9.0f + (float)h * 2.4f) * 0.9f;
			in->sz[h] = cosf(g_time * 7.0f + (float)h) * 0.8f;
			in->yset[h] = 0.3f * sinf(g_time * 8.0f + (float)h);
		}
		b->stuckT = 0.0f; b->stuckN = 0; b->stuckPos = b->pos;
		return;
	}

	b->think -= DT;
	b->goalAge += DT;
	if (b->cool > 0.0f) b->cool -= DT;
	bool running = (g_phase == PH_RUNNING);
	if (g_phase == PH_END || (b->monster && !running) || b->stun > 0.0f) {
		b->stuckT = 0.0f; b->stuckN = 0; b->stuckPos = b->pos;
		return;
	}

	int myNode = node_of(b->pos);
	V3 wish = v3(0, 0, 0);
	float speed = BOT_FLEE_SPEED;
	bool lunge = false;
	V3 lungeD = v3(0, 0, 0);

	if (b->monster) {
		speed = BOT_MONSTER_SPEED;
		bool h0 = b->hand[0].held >= 0, h1 = b->hand[1].held >= 0;
		if (h0 || h1) {                                       /* hold, then pull the arms apart */
			int vi = h0 ? b->hand[0].held : b->hand[1].held;
			bool both = (b->hand[0].held == vi && b->hand[1].held == vi);
			b->holdT += DT;
			if (b->holdT > BOT_HOLD_MAX) {                        /* can't rip from here: let go, then go again */
				b->holdT = 0.0f;
				b->cool = 1.2f;
				return;
			}
			in->grabA = true;
			V3 d = v3sub(g_act[vi].pos, b->pos);
			*dyaw = clampf(wrap_pi(atan2f(-d.x, -d.z) - b->yaw), -BOT_TURN_RATE * DT, BOT_TURN_RATE * DT);
			for (int h = 0; h < 2; h++) {
				in->sx[h] = (h == 0 ? -0.22f : 0.22f);
				in->sz[h] = 0.8f;
				in->yset[h] = 0.4f;
			}
			if (both && b->holdT > BOT_HOLD_T) {
				in->sx[0] = -1.0f; in->sx[1] = 1.0f;
				in->sz[0] = in->sz[1] = 0.3f;
			}
			b->stuckT = 0.0f; b->stuckN = 0; b->stuckPos = b->pos;
			return;
		}
		b->holdT = 0.0f;

		/* pick the runner that is closest by PATH (not through walls), stick with it unless
		 * another one is clearly closer */
		bool tOK = b->target >= 0 && g_act[b->target].alive && !g_act[b->target].monster;
		if (b->think <= 0.0f || !tOK) {
			static int ds[NNODE];
			bfs(myNode, ds);
			int best = -1;
			float bd = 1e9f;
			for (int i = 0; i < NUM_ACTORS; i++) {
				if (i == e || !g_act[i].alive || g_act[i].monster) continue;
				float d = (float)ds[node_of(g_act[i].pos)];
				if (i == b->target) d -= 2.0f;
				if (d < bd) { bd = d; best = i; }
			}
			b->target = best;
			bfs(best >= 0 ? node_of(g_act[best].pos) : myNode, b->dist);
			b->think = 0.25f;
		}
		if (b->target < 0) return;                            /* nobody left to chase */

		Actor *t = &g_act[b->target];
		V3 d = v3sub(t->pos, b->pos);
		V3 flat = v3(d.x, 0.0f, d.z);
		float dist = v3len(d);
		if (dist < BOT_SIGHT_R && fabsf(d.y) < 1.6f && b->dist[myNode] <= 2) {   /* close by path (not across a gap) and on my level: do I see them? */
			if (--b->sightT <= 0) {
				b->sightT = 3;
				b->sees = floor_clear(b->pos, t->pos, myNode / NCELL) && los(v3add(b->pos, v3(0, 0.1f, 0)), t->pos);
			}
		} else {
			b->sees = false;
		}
		if (b->sees && v3len(flat) > 0.3f) wish = v3norm(flat);                  /* run straight at them */
		else if (!bot_path_wish(b, &wish) && v3len(flat) > 0.3f && fabsf(d.y) < 1.6f) wish = v3norm(flat);
		lunge = b->sees && dist < BOT_LUNGE_R && b->cool <= 0.0f;
		lungeD = d;
	} else {
		/* runner: always heading somewhere the monster can not get to first */
		refresh_monster_field();
		int dg = b->dist[myNode];                             /* steps left to my current goal */
		bool atGoal = (dg <= 0 || dg >= 9999);
		bool stale = (b->think <= 0.0f) || (atGoal && (!b->selfPick || b->goalAge > 0.3f));
		if (!stale && b->goalAge > 0.3f && (float)g_dmField[b->goal] < 1.25f * (float)dg + 1.0f)
			stale = true;                                     /* the monster could beat me there now */
		if (stale) {
			bot_pick_escape(b, myNode);
			b->think = ((g_dmField[myNode] < 10) ? 0.35f : 1.0f) * (0.75f + 0.5f * frand01());   /* a little random so bots never plan together */
		}
		bot_path_wish(b, &wish);
	}

	if (b->nudge > 0.0f) {                                    /* wedged: shuffle back toward the cell centre */
		b->nudge -= DT;
		V3 w = v3sub(node_pos(myNode), b->pos); w.y = 0.0f;
		if (v3len(w) > 0.1f) wish = v3norm(w);
	}

	if (v3len(wish) > 0.01f) {
		float align = bot_gait(b, wish, speed, in, dyaw);
		in->mx = wish.x * speed * align;
		in->mz = wish.z * speed * align;
		if (v3len(v3sub(b->pos, b->stuckPos)) > 0.8f) { b->stuckPos = b->pos; b->stuckT = 0.0f; b->stuckN = 0; }
		else if ((b->stuckT += DT) > 1.5f) {                  /* not getting anywhere */
			b->stuckT = 0.0f; b->stuckPos = b->pos;
			if (++b->stuckN >= 3) {                           /* last resort: hop to the next cell */
				int nx = step_down(myNode, b->dist);
				place_actor(e, nx != myNode ? nx : myNode);
				g_dbgUnstick++;
				b->stuckN = 0;
			} else {
				b->nudge = 0.6f;
			}
		}
	} else {
		bot_stance(in, 0.1f);
		b->stuckT = 0.0f; b->stuckN = 0; b->stuckPos = b->pos;
	}

	if (lunge) {                                              /* arms out, grab */
		in->grabA = true;
		if (v3len(wish) < 0.01f)
			*dyaw = clampf(wrap_pi(atan2f(-lungeD.x, -lungeD.z) - b->yaw), -BOT_TURN_RATE * DT, BOT_TURN_RATE * DT);
		float ry = clampf(lungeD.y / ARM_REACH, -0.8f, 0.9f);
		for (int h = 0; h < 2; h++) {
			in->sx[h] = (h == 0 ? -0.2f : 0.2f);
			in->sz[h] = 1.0f;
			in->yset[h] = ry;
		}
	}
}

/* ---------------------------------------------------------------------------
 *  Round flow
 * ------------------------------------------------------------------------- */
static void start_round(void)
{
	g_round++;
	grab_clear();
	g_partRound = true;
	g_quality = 0; g_slowFrames = 0;               /* start every round at full detail; it drops again if the game struggles */
	g_monster = rand() % NUM_ACTORS;
	memset(g_gib, 0, sizeof(g_gib)); gore_clear();
	memset(g_half, 0, sizeof(g_half));
	g_deadT = 0.0f; g_hurt = 0.0f; g_catcher = -1;

	int centerNode = node_id(0, 5, 5);
	static int dm[NNODE];
	bfs(centerNode, dm);
	int nodeOf[NUM_ACTORS];
	for (int e = 0; e < NUM_ACTORS; e++) {
		int n = centerNode;
		if (e != g_monster) {
			for (int t = 0; t < 300; t++) {
				n = random_node();
				bool clash = false;
				for (int k = 0; k < e; k++) if (nodeOf[k] == n) clash = true;
				if (dm[n] >= 6 && !clash) break;
			}
		}
		nodeOf[e] = n;
	}
	for (int e = 0; e < NUM_ACTORS; e++) {
		Actor *a = &g_act[e];
		float keepYaw = a->yaw, keepPitch = a->pitch;
		memset(a, 0, sizeof(*a));
		a->alive = true;
		a->monster = (e == g_monster);
		a->skin = (e == 0) ? g_set.furSkin : (g_set.furSkin + e) % 6;
		a->hat = (e == 0 || (rand() & 1)) ? 0 : 1 + rand() % COS_SHOP_N;
		a->face = (e == 0 || (rand() & 1)) ? 0 : 1 + rand() % COS_SHOP_N;
		a->yaw = (e == 0) ? keepYaw : frand01() * 6.28f;
		a->pitch = (e == 0) ? keepPitch : 0.0f;
		a->goal = nodeOf[e];
		a->target = -1;
		a->think = frand01() * 0.6f;               /* so the bots do not all plan their routes in the same frame */
		place_actor(e, nodeOf[e]);
	}
	g_spawnNode = nodeOf[0];
	g_phase = PH_INTERMISSION;
	g_phaseT = INTERMISSION_T;
	g_msgTimer = 0;
}

static void end_round(bool monsterWon)
{
	g_phase = PH_END;
	g_phaseT = ROUND_END_T;
	if (g_online && !g_partRound) { set_msg("ROUND OVER", 300); return; }     /* you only watched this one */
	bool youWin = g_act[0].monster ? monsterWon : (g_act[0].alive && !monsterWon);
	pass_xp(XP_ROUND + (youWin ? XP_WIN : 0));
	if (youWin) { g_wins++; wallet_add(COINS_ROUND_WIN); } else g_losses++;
	set_msg(youWin ? "YOU WIN THE ROUND!" : "YOU LOSE THE ROUND", 300);
}

static void round_update(void)
{
	if (g_phase == PH_INTERMISSION) {
		g_phaseT -= DT;
		if (g_phaseT <= 0.0f) {
			g_phase = PH_RUNNING; g_phaseT = ROUND_T;
			set_msg(g_act[0].monster ? "GO! CATCH THEM ALL" : "GO! RUN!", 120);
		}
	} else if (g_phase == PH_RUNNING) {
		g_phaseT -= DT;
		if (count_runners() == 0) end_round(true);
		else if (g_phaseT <= 0.0f) end_round(false);
		else if (!g_act[0].alive) {                    /* spectating: skip ahead a little later */
			g_deadT += DT;
			if (g_deadT > 4.0f) end_round(true);
		}
	} else {
		g_phaseT -= DT;
		if (g_phaseT <= 0.0f) start_round();
	}
}

/* ---------------------------------------------------------------------------
 *  ONLINE, part 2: keeping the game in step with the server.
 *
 *  Everybody simulates THEIR OWN body (so your movement feels exactly like offline) and sends
 *  its pose 15 times a second.  The server relays the poses, runs the round clock and picks the
 *  monster.  The monster is the referee for holding: it says who it holds (inside its pose),
 *  announces throws and rips as small events, and the victim's game follows the monster's hands.
 *
 *  Messages are tiny binary packets (see server/worker.js for the same layout).
 *    me -> server : 'P' + pose(36) | 'R' victim | 'H' victim vx vy vz | 'p' seq
 *    server -> me : 'W' id | 'T' snapshot | 'R' victim by | 'H' victim vx vy vz | 'p' seq | 'F' (full)
 * ------------------------------------------------------------------------- */
#define POSE_LEN 36

static const char *k_mapNames[2] = { "BACKROOMS", "SCHOOL" };

typedef struct {
	bool  used;                 /* a real player sits in this slot                */
	int   id;                   /* its id on the server                           */
	bool  have, fresh;          /* got a pose yet / next pose must snap           */
	V3    pos, vel, off[2];     /* latest received (off = hand offset from body)  */
	V3    curOff[2];            /* smoothed hand offsets                          */
	float yaw, pitch, tRecv;
	int   holdsMe;              /* bit0 / bit1: its left / right hand holds ME    */
	V3    prevH[2];             /* hand positions last step (for hit sounds) */
	bool  touch[2], hInit;
	bool  sand, dead;           /* this player is in the sandbox / says it is dead (sandbox) */
	float noRevive;             /* do not show it alive again before this time */
	char  name[16];             /* the name that player chose (empty = not received yet) */
} NetRemote;

static NetRemote g_nr[NUM_ACTORS];          /* index = local actor slot (0 = you, unused) */
static struct {
	int   myId;                 /* -1 until the server says hello                 */
	bool  welcomed, gotSnap, full;
	int   round;
	float holdGrace;            /* ignore "you are held" for a moment after a throw */
	float armIgnore;            /* ignore "arm ripped off" news in other players' poses for a moment after a round starts */
	float sendT, pingT, nameT;
	bool  nameDone;             /* the server has answered our name / console check */
	u8    rel[8];               /* per server id: 0 nobody, 1 you asked, 2 they asked, 3 friends, 4 can't (old game) */
	int   ping;                 /* ms                                             */
	u64   pingSentAt;
	u16   pingSeq;
	int   nPlayers;
	int   latest;               /* newest game version the server knows about (0 = not told yet) */
	int   map;                  /* the map of the monster game: 0 = backrooms, 1 = school */
	bool  voting;               /* the players are voting for the next map */
	int   roundsLeft;           /* rounds left on this map before the next vote */
	int   votes[2];             /* votes for backrooms / school */
	int   myVote;               /* 0 = none yet, 1 = backrooms, 2 = school */
	int   sandMask;             /* players who are in the sandbox (bit per player id) */
	bool  inSandbox, sbxWas;    /* you are in the sandbox / you were standing in a sandbox door last frame */
	int   playMask;             /* players who walked into the portal (queued / playing the round) */
	int   nQueued;
	bool  queued;              /* ... and you are one of them */
	bool  inGame;              /* you are inside the round (backrooms), not in the hangout */
	bool  portalWas;           /* you were standing in the portal last frame */
} g_net;

static void put_i16(u8 *p, float v, float scale)
{
	int i = (int)lrintf(clampf(v * scale, -32767.0f, 32767.0f));
	p[0] = (u8)(i & 255);
	p[1] = (u8)((i >> 8) & 255);
}
static float get_i16(const u8 *p, float scale)
{
	return (float)(s16)(u16)(p[0] | (p[1] << 8)) / scale;
}

static void net_reset(void)
{
	memset(g_nr, 0, sizeof(g_nr));
	memset(&g_net, 0, sizeof(g_net));
	g_net.myId = -1;
	g_net.round = -1;
	balls_reset();
}

static int net_slot_of(int id)            /* server id -> local actor slot, or -1 */
{
	if (id < 0 || id >= NUM_ACTORS || g_net.myId < 0) return -1;
	if (id == g_net.myId) return 0;
	for (int s = 1; s < NUM_ACTORS; s++)
		if (g_nr[s].used && g_nr[s].id == id) return s;
	return -1;
}
static int net_id_of_slot(int s)          /* local actor slot -> server id, or 255 */
{
	if (s == 0) return g_net.myId >= 0 ? g_net.myId : 255;
	if (s > 0 && s < NUM_ACTORS && g_nr[s].used) return g_nr[s].id;
	return 255;
}

/* "BOT 3" offline, "PLAYER 3" online */
static void who_name(int slot, char *out, size_t n)
{
	if (g_online) snprintf(out, n, "PLAYER %d", net_id_of_slot(slot) + 1);
	else          snprintf(out, n, "BOT %d", slot);
}

static void net_add_remote(int id)
{
	for (int s = 1; s < NUM_ACTORS; s++) {
		if (g_nr[s].used) continue;
		memset(&g_nr[s], 0, sizeof(g_nr[s]));
		g_nr[s].used = true;
		g_nr[s].id = id;
		g_nr[s].fresh = true;
		Actor *a = &g_act[s];
		memset(a, 0, sizeof(*a));
		a->alive = true;
		a->skin = (g_set.furSkin + s) % 6;
		a->target = -1;
		if (g_zone != 0) place_actor_pos(s, lobby_spawn(id));
		else place_actor(s, node_id(0, 5, 5));
		a->reach = ARM_REACH;
		a->aspeed = 1.0f;
		return;
	}
}

static void net_drop_remote(int s)
{
	g_nr[s].used = false;
	g_act[s].alive = false;
	for (int e = 0; e < NUM_ACTORS; e++) {
		if (g_act[e].holder == s) { g_act[e].holder = -1; g_act[e].tear = 0.0f; }
		for (int h = 0; h < 2; h++)
			if (g_act[e].hand[h].held == s) g_act[e].hand[h].held = -1;
	}
}

/* every runner starts somewhere different (same answer on every 3DS, so nobody needs to agree) */
static int net_spawn_node(int seed, int id)
{
	static int dm[NNODE];
	int center = node_id(0, 5, 5);
	bfs(center, dm);
	u32 s = (u32)seed * 2654435761u + (u32)(id + 1) * 40503u + 12345u;
	for (int t = 0; t < 400; t++) {
		s = s * 1664525u + 1013904223u;
		int c = (int)((s >> 8) % (u32)NNODE);
		if (g_nodeReach[c] && !g_nodeRamp[c] && dm[c] >= 6) return c;
	}
	return center;
}

/* a new round (or first look at the lobby): reset everybody */
static void net_begin_round(int round, int monId, int seed, int aliveM, bool inGame)
{
	g_round = round;
	g_net.armIgnore = 0.6f;
	grab_clear();
	if (inGame) g_net.inSandbox = false;
	g_zone = inGame ? (g_net.map ? 2 : 0) : (g_net.inSandbox ? 3 : 1);     /* a round = the backrooms or the school, otherwise the hangout (or the sandbox) */
	g_quality = 0; g_slowFrames = 0;
	memset(g_gib, 0, sizeof(g_gib)); gore_clear();
	memset(g_half, 0, sizeof(g_half));
	g_deadT = 0.0f; g_hurt = 0.0f; g_catcher = -1;
	g_monster = (monId == 255 || !inGame) ? -1 : net_slot_of(monId);
	int center = node_id(0, 5, 5);
	for (int e = 0; e < NUM_ACTORS; e++) {
		bool here = (e == 0) || g_nr[e].used;
		Actor *a = &g_act[e];
		float ky = a->yaw, kp = a->pitch;
		int keepSkin = a->skin;
		memset(a, 0, sizeof(*a));
		if (!here) continue;
		int id = net_id_of_slot(e);
		a->alive = !inGame || ((id < 8) && (((aliveM >> id) & 1) != 0));       /* in the hangout everybody is simply there */
		a->monster = inGame && (monId != 255 && id == monId);
		a->skin = (e == 0) ? g_set.furSkin : keepSkin % 6;
		a->yaw = (e == 0) ? ky : 0.0f;
		a->pitch = (e == 0) ? kp : 0.0f;
		a->target = -1;
		int node = center;
		if (e == 0 && !a->monster) node = net_spawn_node(seed, id);
		if (!inGame) place_actor_pos(e, lobby_spawn(id));
		else if (g_zone == 2) place_actor_pos(e, school_round_spawn(seed, id, a->monster));
		else place_actor(e, node);
		a->reach = ARM_REACH;
		a->aspeed = 1.0f;
		if (e == 0) g_spawnNode = node;
		else { g_nr[e].fresh = true; g_nr[e].have = false; g_nr[e].holdsMe = 0; g_nr[e].hInit = false; }
	}
	g_partRound = g_act[0].alive;
}

/* a pose from another player */
static void net_apply_pose(int s, const u8 *p)
{
	Actor *a = &g_act[s];
	NetRemote *r = &g_nr[s];
	a->skin = (p[1] & 7) % 6;
	a->mform = (p[1] >> 4) & 1;
	if (g_net.armIgnore <= 0.0f) {                              /* how mushed their face is (bits 5-7) */
		float nd = (float)((p[1] >> 5) & 7) / 3.5f;
		if (nd > a->dmg + 0.16f && a->alive) hit_fx(a->pos, v3(0, 0, 0), false);       /* somebody else got hit: show it */
		a->dmg = fmaxf(a->dmg, nd);
	}
	a->hat = p[7] & 15;
	a->face = (p[7] >> 4) & 15;
	if (a->hat > COS_PER_SLOT) a->hat = 0;
	if (a->face > COS_PER_SLOT) a->face = 0;
	a->reach = fmaxf(0.5f, (float)(p[2] & 0x7F) * 0.01f);
	if (g_zone == 3) a->monster = (p[2] & 0x80) != 0;        /* in the sandbox anybody can choose to be the monster */
	r->dead = (p[6] == 0);
	a->hand[0].grabbed = (p[0] & 1) != 0;
	a->hand[1].grabbed = (p[0] & 2) != 0;
	a->hand[0].part = (p[0] >> 2) & 3;                          /* which part of its victim each hand holds */
	a->hand[1].part = (p[0] >> 4) & 3;
	if (g_net.armIgnore <= 0.0f) {                               /* arms that player lost (bits 6 and 7) */
		for (int q = 0; q < 2; q++) {
			bool off = (p[0] & (0x40 << q)) != 0;
			if (off && !a->armOff[q]) arm_off(s, q, shoulder_pos(a, q), v3(0, 0, 0));
			/* (an arm that is gone stays gone until the next round starts: a late or old pose must never give it back) */
		}
	}
	int hl = p[3], hr = p[4];
	float tear = (float)p[5] / 255.0f, stretch = fmaxf(1.0f, (float)p[6] / 50.0f);
	r->pos = v3(get_i16(p + 8, 100.0f), get_i16(p + 10, 100.0f), get_i16(p + 12, 100.0f));
	r->vel = v3(get_i16(p + 14, 100.0f), get_i16(p + 16, 100.0f), get_i16(p + 18, 100.0f));
	r->yaw = get_i16(p + 20, 10000.0f);
	r->pitch = get_i16(p + 22, 10000.0f);
	for (int h = 0; h < 2; h++)
		r->off[h] = v3(get_i16(p + 24 + h * 6, 100.0f), get_i16(p + 26 + h * 6, 100.0f), get_i16(p + 28 + h * 6, 100.0f));
	r->tRecv = g_time;
	r->have = true;

	/* who is this player holding?  (only a monster ever holds anybody) */
	a->hand[0].held = (hl != 255) ? net_slot_of(hl) : -1;
	a->hand[1].held = (hr != 255) ? net_slot_of(hr) : -1;
	for (int v = 0; v < NUM_ACTORS; v++) {
		if (v == s || (v != 0 && !g_nr[v].used)) continue;
		Actor *va = &g_act[v];
		int vid = net_id_of_slot(v);
		bool l = (hl == vid), rr = (hr == vid);
		if (l || rr) {
			if (v == 0 && g_net.holdGrace > 0.0f) continue;       /* just thrown: ignore the old "held" state */
			va->holder = s;
			if (l && rr) { va->tear = tear; va->stretch = stretch; } else va->tear = 0.0f;
			if (v == 0) r->holdsMe = (l ? 1 : 0) | (rr ? 2 : 0);
		} else if (va->holder == s) {
			va->holder = -1;
			va->tear = 0.0f;
			if (v == 0) r->holdsMe = 0;
		}
	}
}

/* every 1/60 s: glide a remote player toward what the network last told us */
static void net_remote_step(int e)
{
	Actor *a = &g_act[e];
	NetRemote *r = &g_nr[e];
	if (!r->used || !a->alive || !r->have) return;
	if (a->holder < 0 && a->stretch != 1.0f) a->stretch += (1.0f - a->stretch) * 0.25f;
	float age = clampf(g_time - r->tRecv, 0.0f, 0.15f);
	V3 tgt = v3add(r->pos, v3mul(r->vel, age));
	if (r->fresh || v3len(v3sub(tgt, a->pos)) > 3.0f) {
		a->pos = tgt;
		a->yaw = r->yaw; a->pitch = r->pitch;
		for (int h = 0; h < 2; h++) r->curOff[h] = r->off[h];
		r->fresh = false;
	} else {
		if (a->holder != 0) a->pos = v3add(a->pos, v3mul(v3sub(tgt, a->pos), 0.30f));   /* held by YOU: your own game moves them */
		a->yaw = wrap_pi(a->yaw + wrap_pi(r->yaw - a->yaw) * 0.35f);
		a->pitch += (r->pitch - a->pitch) * 0.35f;
		for (int h = 0; h < 2; h++) r->curOff[h] = v3add(r->curOff[h], v3mul(v3sub(r->off[h], r->curOff[h]), 0.40f));
	}
	a->vel = r->vel;
	for (int h = 0; h < 2; h++) a->hand[h].H = v3add(a->pos, r->curOff[h]);
	for (int h = 0; h < 2; h++) a->hand[h].elbow = arm_elbow(a, h, shoulder_pos(a, h), a->hand[h].H);
	for (int h = 0; h < 2; h++) {                       /* hit sounds for their hands (their own 3DS does the physics, so we just look) */
		V3 H = a->hand[h].H;
		bool touching = sfx_surface_at(H, HAND_R + 0.07f) >= 0;
		float spd = r->hInit ? v3len(v3sub(H, r->prevH[h])) / DT : 0.0f;
		if (touching && !r->touch[h] && a->holder < 0) sfx_hand_hit(e, H, spd);
		r->touch[h] = touching;
		r->prevH[h] = H;
	}
	r->hInit = true;
	hammer_step(e);                                     /* their hammer: impact sounds, drips */
}

/* you are held by another player's monster: follow its hands (what the monster's own game does to its victims) */
static void net_follow_holder(void)
{
	Actor *me = &g_act[0];
	if (!me->alive || me->holder <= 0) return;
	const Actor *m = &g_act[me->holder];
	int mask = g_nr[me->holder].holdsMe;
	if (!mask) return;
	V3 target = (mask == 3) ? v3mul(v3add(m->hand[0].H, m->hand[1].H), 0.5f) : m->hand[mask == 1 ? 0 : 1].H;
	target = v3add(target, yaw_rot(v3(0, 0, -0.30f), m->yaw));
	me->pos = v3add(me->pos, v3mul(v3sub(target, me->pos), 0.5f));
	resolve_sphere(&me->pos, BODY_R, NULL);
	me->vel = v3(0, 0, 0);
}

/* A name travels as a special 'V' (voice) message: the server hands every 'V' message to the other players as it is, so it
 * needs no change.  Layout: 'V' 0 0 0 0xFF name...  (a real voice packet never has 0xFF in the step-index byte). */
static void name_clean(char *dst, size_t cap, const char *src, int n)
{
	int o = 0;
	for (int i = 0; i < n && src[i] && o < 12 && o < (int)cap - 1; i++) {
		char c = src[i];
		if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
		if (c == ' ') { if (o > 0 && dst[o - 1] != ' ') dst[o++] = c; }
		else if (strchr(k_fontChars, c)) dst[o++] = c;
	}
	while (o > 0 && dst[o - 1] == ' ') o--;
	dst[o] = 0;
}

/* this console's secret number.  Only the server sees it; it is what a username belongs to */
static u64 g_devId = 0;
static void dev_id_load(void)
{
	if (R_FAILED(cfguInit())) return;
	u64 h = 0;
	if (R_SUCCEEDED(CFGU_GenHashConsoleUnique(0x3D5A1, &h))) g_devId = h;
	cfguExit();
}
static void name_save(void);

/* 'N' console(8 bytes) name... : "this is my console and the name I want" */
static void net_send_name(void)
{
	if (!g_devId) return;
	u8 m[9 + 16];
	m[0] = 'N';
	for (int i = 0; i < 8; i++) m[1 + i] = (u8)(g_devId >> (8 * i));
	int n = (int)strlen(g_playerName);
	if (n > 12) n = 12;
	memcpy(m + 9, g_playerName, (size_t)n);
	nt_send_event(m, 9 + n);
}

static void net_name_recv(int id, const u8 *d, int n)
{
	int vs = net_slot_of(id);
	if (vs > 0) name_clean(g_nr[vs].name, sizeof(g_nr[vs].name), (const char *)d, n);
}

static void net_send_rip(int slot)
{
	u8 m[2] = { 'R', (u8)net_id_of_slot(slot) };
	nt_send_event(m, 2);
}

static void net_send_smash(int slot)             /* a hammer kill: the same 'R' message with a 3rd byte (1 = smashed, not ripped) */
{
	u8 m[3] = { 'R', (u8)net_id_of_slot(slot), 1 };
	nt_send_event(m, 3);
}

static void net_send_hurt(int slot, float add)   /* tell ONE victim it was hit by the hammer (a special 'H' message, x speed 327.66) */
{
	u8 m[8] = { 'H', (u8)net_id_of_slot(slot), 0xFE, 0x7F, (u8)clampf(add * 100.0f + 0.5f, 1.0f, 255.0f), 0, 0, 0 };
	nt_send_event(m, 8);
}

static void net_send_throw(int slot, V3 v)
{
	u8 m[8];
	m[0] = 'H';
	m[1] = (u8)net_id_of_slot(slot);
	put_i16(m + 2, v.x, 100.0f);
	put_i16(m + 4, v.y, 100.0f);
	put_i16(m + 6, v.z, 100.0f);
	nt_send_event(m, 8);
}

/* the monster tells ONE victim that arm(s) came off.  It travels as a special 'H' message (a throw whose x speed is
 * 327.67 m/s, which no real throw ever has) so the server does not need to change.  Everybody else learns it from the
 * victim's own pose (bits 6 and 7 of its first byte). */
static void net_send_arm_rip(int slot, int mask)
{
	u8 m[8] = { 'H', (u8)net_id_of_slot(slot), 0xFF, 0x7F, (u8)(mask & 3), 0, 0, 0 };
	nt_send_event(m, 8);
}

static void net_send_balls(void)
{
	if (!balls_active()) return;
	for (int i = 0; i < NUM_BALLS; i++) {
		const Ball *b = &g_ball[i];
		if (!ball_live(i) || !(b->mine && b->sendT > 0.0f)) continue;
		u8 m[15];
		m[0] = 'B'; m[1] = (u8)i; m[2] = (u8)((b->held ? 1 : 0) | ((b->kind & 7) << 1));
		put_i16(m + 3, b->p.x, 100.0f);  put_i16(m + 5, b->p.y, 100.0f);  put_i16(m + 7, b->p.z, 100.0f);
		put_i16(m + 9, b->v.x, 100.0f);  put_i16(m + 11, b->v.y, 100.0f); put_i16(m + 13, b->v.z, 100.0f);
		nt_send_ball(i, m, (int)sizeof(m));
	}
}

/* a football state from another player: 'B' sender id flags pos(6) vel(6) */
static void net_send_prop_off(int i)                         /* tell everybody a prop is gone (flag bit 4) */
{
	u8 m[15];
	memset(m, 0, sizeof(m));
	m[0] = 'B'; m[1] = (u8)i; m[2] = 0x10;
	nt_send_ball(i, m, (int)sizeof(m));
}

static void net_ball_recv(const u8 *m, int len)
{
	if (len < 16 || !balls_active()) return;
	int sender = m[1], id = m[2];
	if (id >= NUM_BALLS || sender == g_net.myId) return;
	Ball *b = &g_ball[id];
	if (id >= NUM_FOOTBALLS) {                                 /* a prop of the sandbox */
		if (g_zone != 3) return;
		if (m[3] & 0x10) { b->on = false; b->held = false; b->mine = false; b->rheld = false; return; }     /* somebody removed it */
		if (!b->on) { memset(b, 0, sizeof(*b)); b->on = true; b->ax = v3(1, 0, 0); }
		b->kind = clampi((m[3] >> 1) & 7, 1, 3);
	} else if (g_zone != 1) return;
	if (b->held) {                                             /* two people grabbed it at once: the lower player number keeps it */
		if (sender < g_net.myId) b->held = false; else return;
	}
	V3 rp = v3(get_i16(m + 4, 100.0f), get_i16(m + 6, 100.0f), get_i16(m + 8, 100.0f));
	V3 rv = v3(get_i16(m + 10, 100.0f), get_i16(m + 12, 100.0f), get_i16(m + 14, 100.0f));
	b->mine = false;
	b->rheld = (m[3] & 1) != 0;
	b->rT = 0.5f;
	if (v3len(v3sub(rp, b->p)) > 1.5f) b->p = rp; else b->p = v3add(b->p, v3mul(v3sub(rp, b->p), 0.6f));
	b->v = rv;
}

static void net_send_my_pose(void)
{
	u8 m[1 + POSE_LEN];
	memset(m, 0, sizeof(m));
	m[0] = 'P';
	u8 *p = m + 1;
	const Actor *a = &g_act[0];
	p[0] = (u8)((a->hand[0].grabbed ? 1 : 0) | (a->hand[1].grabbed ? 2 : 0));
	for (int h = 0; h < 2; h++)                                 /* what my hands hold (bits 2-5) and which arms I lost (bits 6-7) */
		if (a->hand[h].held >= 0) p[0] |= (u8)((a->hand[h].part & 3) << (2 + 2 * h));
	if (a->armOff[0]) p[0] |= 0x40;
	if (a->armOff[1]) p[0] |= 0x80;
	p[1] = (u8)((a->skin % 6) | ((a->mform ? 1 : 0) << 4) | (clampi((int)(a->dmg * 3.5f + 0.5f), 0, 7) << 5));      /* fur skin + monster form + how mushed my face is */
	p[2] = (u8)clampf(ARM_REACH * st_reach() * 100.0f + 0.5f, 0.0f, 255.0f);
	if (g_zone == 3 && a->monster) p[2] |= 0x80;               /* sandbox: I chose to be the monster */
	int hid[2] = { 255, 255 };
	for (int h = 0; h < 2; h++)
		if (a->hand[h].held >= 0) hid[h] = net_id_of_slot(a->hand[h].held);
	p[3] = (u8)hid[0];
	p[4] = (u8)hid[1];
	p[5] = 0; p[6] = 50;
	if (!a->alive) p[6] = 0;                                  /* "I am dead" (the sandbox uses it) */
	p[7] = (u8)((g_wal.hat & 15) | ((g_wal.face & 15) << 4));      /* what I wear (spare pose byte) */
	if (hid[0] != 255 && hid[0] == hid[1]) {                  /* both hands on one victim: share the stretch + tear */
		const Actor *v = &g_act[a->hand[0].held];
		p[5] = (u8)clampf(v->tear * 255.0f + 0.5f, 0.0f, 255.0f);
		p[6] = (u8)clampf(v->stretch * 50.0f + 0.5f, 50.0f, 255.0f);
	}
	put_i16(p + 8, a->pos.x, 100.0f);  put_i16(p + 10, a->pos.y, 100.0f); put_i16(p + 12, a->pos.z, 100.0f);
	put_i16(p + 14, a->vel.x, 100.0f); put_i16(p + 16, a->vel.y, 100.0f); put_i16(p + 18, a->vel.z, 100.0f);
	put_i16(p + 20, a->yaw, 10000.0f);
	put_i16(p + 22, a->pitch, 10000.0f);
	for (int h = 0; h < 2; h++) {
		V3 o = v3sub(a->hand[h].H, a->pos);
		put_i16(p + 24 + h * 6, o.x, 100.0f); put_i16(p + 26 + h * 6, o.y, 100.0f); put_i16(p + 28 + h * 6, o.z, 100.0f);
	}
	nt_send_pose(m, (int)sizeof(m));
}

/* ---------------------------------------------------------------------------
 *  ONLINE, part 3: VOICE CHAT (open mic, like Gorilla Tag: just talk)
 *
 *  Your microphone is always listening while you are online and not muted.  When you talk, the sound is
 *  squeezed (4-bit IMA ADPCM, 8180 Hz, about 4 KB/s), cut into ~59 ms packets and sent to the server, which
 *  hands every packet to the other players straight away.  Silence is NOT sent (that keeps the free server plan cheap).
 *  Everybody you hear comes out of the 3DS speakers on their own channel, and like in Gorilla Tag the voices are
 *  positional: people close to you are loud, far away people are quiet, and you hear which side they are on.
 *  The mute button (bottom screen, top bar, and the pause menu) switches the microphone completely off.
 *
 *  Needs: the microphone (every 3DS has one) and, for hearing others, the DSP firmware file sdmc:/3ds/dspfirm.cdc
 *  (the same file every homebrew with sound uses).  Without it you can still talk, you just hear nothing.
 * ------------------------------------------------------------------------- */
#define VC_RATE           8180          /* mic + playback sample rate (Hz)                              */
#define VC_FRAME          480           /* samples per voice packet (about 59 ms)                       */
#define VC_MIC_BUF        0x4000        /* microphone ring buffer (bytes, ~1 s)                         */
#define VC_RING           6             /* packets that can wait for playback, per speaker              */
#define VC_SPK            (NUM_ACTORS - 1)
#define VC_PREBUF         2             /* packets collected before a voice starts playing (smoothness) */
#define VC_GAIN           2.0f          /* software volume boost for the (quiet) 3DS microphone         */
#define VC_FACE_QUIET     150.0f        /* talking face: this loudness or less = closed                 */
#define VC_FACE_YELL      5000.0f       /* ... this loudness = biggest eyes and mouth (lower = easier)  */
#define VC_VAD_MIN        120.0f        /* quietest sound that counts as talking (raised by room noise) */
#define VC_HANG           10            /* keep sending this many packets after you stop talking        */
#define VC_NEAR           5.0f          /* closer than this (metres): full volume                       */
#define VC_FAR            30.0f         /* this far away or more: quietest                              */
#define VC_FLOOR          0.15f         /* ... which is still this loud (so nobody is totally silent)   */
#define VOICE_START_MUTED 0             /* 1 = you start every online game muted                        */

static const s16 k_imaStep[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130,
	143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282,
	1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,
	9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};
static const s8 k_imaIdx[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };

static u8 ima_enc(int *pred, int *idx, int s)          /* one sample -> 4 bits */
{
	int step = k_imaStep[*idx];
	int diff = s - *pred;
	int code = 0;
	if (diff < 0) { code = 8; diff = -diff; }
	int d = step >> 3;
	if (diff >= step) { code |= 4; diff -= step; d += step; }
	step >>= 1;
	if (diff >= step) { code |= 2; diff -= step; d += step; }
	step >>= 1;
	if (diff >= step) { code |= 1; d += step; }
	*pred = clampi(*pred + ((code & 8) ? -d : d), -32768, 32767);
	*idx = clampi(*idx + k_imaIdx[code], 0, 88);
	return (u8)code;
}

static s16 ima_dec(int *pred, int *idx, int code)      /* 4 bits -> one sample */
{
	int step = k_imaStep[*idx];
	int d = step >> 3;
	if (code & 4) d += step;
	if (code & 2) d += step >> 1;
	if (code & 1) d += step >> 2;
	*pred = clampi(*pred + ((code & 8) ? -d : d), -32768, 32767);
	*idx = clampi(*idx + k_imaIdx[code & 15], 0, 88);
	return (s16)*pred;
}

typedef struct {
	ndspWaveBuf wb[VC_RING];     /* packets queued for the speaker channel           */
	int   next;                  /* which one to fill next                           */
	bool  buffering;             /* collecting packets before playing                */
	float lastRx, talkT;         /* when the last packet came in (game seconds)      */
	float mixL, mixR;            /* current left / right loudness                    */
	float lvl[VC_RING], last;    /* loudness of each waiting packet / of the newest  */
} VcSpk;

static struct {
	bool  on, micOK, micRun, dspUp, outOK, sending;
	u8   *micBuf;
	u32   micSize, rd;           /* mic ring: size and where we have read up to (bytes) */
	int   warm;                  /* frames to ignore right after the mic starts      */
	int   pred, idx;             /* encoder state                                    */
	int   hang;
	u8    seq;
	float dc, noise, level;
	s16   prev[VC_FRAME];        /* the packet before this one (sent first when you start talking) */
	bool  havePrev;
	s16  *mem;                   /* playback memory (linear)                         */
	VcSpk spk[VC_SPK];
} g_vc;
static bool g_vcMuted = VOICE_START_MUTED;

static void voice_mic_run(bool run)
{
	if (!g_vc.micOK || run == g_vc.micRun) return;
	if (run) {
		if (R_SUCCEEDED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED, MICU_SAMPLE_RATE_8180, 0, g_vc.micSize, true))) {
			g_vc.micRun = true;
			g_vc.warm = 12;                              /* ignore the first moments (old data in the buffer) */
			g_vc.hang = 0;
			g_vc.havePrev = false;
		} else {
			g_vc.micOK = false;                          /* the microphone would not start: give up on it */
		}
	} else {
		MICU_StopSampling();
		g_vc.micRun = false;
		g_vc.sending = false;
		g_vc.hang = 0;
		g_vc.level = 0.0f;
	}
}

static void voice_start(void)
{
	if (g_vc.on) return;
	memset(&g_vc, 0, sizeof(g_vc));
	g_vc.on = true;
	g_vc.noise = 100.0f;

	g_vc.micBuf = (u8 *)memalign(0x1000, VC_MIC_BUF);
	if (g_vc.micBuf && R_SUCCEEDED(micInit(g_vc.micBuf, VC_MIC_BUF))) {
		g_vc.micOK = true;
		g_vc.micSize = micGetSampleDataSize() & ~1u;
		if (g_vc.micSize == 0) g_vc.micOK = false;
	} else {
		free(g_vc.micBuf);
		g_vc.micBuf = NULL;
	}

	if (dsp_acquire()) {
		g_vc.dspUp = true;
		g_vc.mem = (s16 *)linearAlloc(sizeof(s16) * VC_SPK * VC_RING * VC_FRAME);
		if (g_vc.mem) {
			float mix[12];
			memset(mix, 0, sizeof(mix));
			mix[0] = mix[1] = 1.0f;
			ndspSetOutputMode(NDSP_OUTPUT_STEREO);
			for (int s = 0; s < VC_SPK; s++) {
				ndspChnReset(s);
				ndspChnSetInterp(s, NDSP_INTERP_LINEAR);
				ndspChnSetRate(s, (float)VC_RATE);
				ndspChnSetFormat(s, NDSP_FORMAT_MONO_PCM16);
				ndspChnSetMix(s, mix);
				ndspChnSetPaused(s, true);
				g_vc.spk[s].buffering = true;
				g_vc.spk[s].mixL = g_vc.spk[s].mixR = 1.0f;
				g_vc.spk[s].talkT = -100.0f;
			}
			g_vc.outOK = true;
		}
	}
	if (g_vc.micOK && !g_vcMuted) voice_mic_run(true);
}

static void voice_stop(void)
{
	if (!g_vc.on) return;
	if (g_vc.micRun) MICU_StopSampling();
	if (g_vc.micOK) micExit();
	free(g_vc.micBuf);
	if (g_vc.dspUp) {
		for (int s = 0; s < VC_SPK; s++) if (g_vc.outOK) ndspChnWaveBufClear(s);
	}
	if (g_vc.mem) linearFree(g_vc.mem);
	memset(&g_vc, 0, sizeof(g_vc));
}

static void voice_toggle_mute(void)
{
	g_vcMuted = !g_vcMuted;
	if (g_vc.on) voice_mic_run(!g_vcMuted);
}

/* squeeze one packet of microphone sound and send it */
static void voice_send_frame(const s16 *pcm, bool onset)
{
	u8 m[5 + VC_FRAME / 2];
	if (onset) g_vc.pred = pcm[0];                       /* a fresh start: no old sound to slide from */
	m[0] = 'V';
	m[1] = g_vc.seq++;
	m[2] = (u8)(g_vc.pred & 255);
	m[3] = (u8)((g_vc.pred >> 8) & 255);
	m[4] = (u8)g_vc.idx;
	for (int i = 0; i < VC_FRAME; i += 2) {
		u8 lo = ima_enc(&g_vc.pred, &g_vc.idx, pcm[i]);
		u8 hi = ima_enc(&g_vc.pred, &g_vc.idx, pcm[i + 1]);
		m[5 + i / 2] = (u8)(lo | (hi << 4));
	}
	nt_send_voice(m, (int)sizeof(m));
}

/* take what the microphone has recorded since last frame, find out if you are talking, send it */
static void voice_capture(void)
{
	const u32 sz = g_vc.micSize;
	u32 last = micGetLastSampleOffset();
	if (sz == 0 || last >= sz) return;
	last &= ~1u;
	if (g_vc.warm > 0) { g_vc.warm--; g_vc.rd = last; return; }
	const u32 fb = (u32)VC_FRAME * 2u;
	u32 avail = (last + sz - g_vc.rd) % sz;
	if (avail > fb * 4u) { g_vc.rd = (last + sz - fb) % sz; avail = fb; }       /* fell behind: skip the old sound */
	for (int guard = 0; avail >= fb && guard < 3; guard++) {
		s16 pcm[VC_FRAME];
		float sum = 0.0f;
		for (int i = 0; i < VC_FRAME; i++) {
			u32 o = (g_vc.rd + 2u * (u32)i) % sz;
			float sv = (float)(*(const s16 *)(g_vc.micBuf + o));
			g_vc.dc += (sv - g_vc.dc) * 0.002f;                              /* remove the constant offset */
			float v = clampf((sv - g_vc.dc) * VC_GAIN, -32767.0f, 32767.0f);
			pcm[i] = (s16)v;
			sum += fabsf(v);
		}
		g_vc.rd = (g_vc.rd + fb) % sz;
		avail -= fb;
		float avg = sum / (float)VC_FRAME;
		g_vc.level += (avg - g_vc.level) * 0.5f;
		/* learn how noisy the room is: talking has to be clearly louder than that */
		if (avg < g_vc.noise * 1.5f) g_vc.noise += (avg - g_vc.noise) * 0.05f;
		else                         g_vc.noise += (avg - g_vc.noise) * 0.002f;
		g_vc.noise = clampf(g_vc.noise, 20.0f, 800.0f);
		bool loud = avg > fmaxf(VC_VAD_MIN, g_vc.noise * 2.5f + 40.0f);
		bool wasSending = g_vc.hang > 0;
		if (loud) g_vc.hang = VC_HANG; else if (g_vc.hang > 0) g_vc.hang--;
		g_vc.sending = g_vc.hang > 0;
		if (g_vc.sending) {
			if (!wasSending && g_vc.havePrev) voice_send_frame(g_vc.prev, true);   /* the start of the word */
			voice_send_frame(pcm, !wasSending && !g_vc.havePrev);
		}
		memcpy(g_vc.prev, pcm, sizeof(pcm));
		g_vc.havePrev = true;
	}
}

/* a voice packet from another player.  p = seq, predictor (2 bytes), step index, then the 4-bit samples */
static void voice_receive(int slot, const u8 *p, int len)
{
	if (slot < 1 || slot > VC_SPK || len < 5) return;
	VcSpk *sp = &g_vc.spk[slot - 1];
	int dl = len - 4;
	if (dl > VC_FRAME / 2) dl = VC_FRAME / 2;
	s16 pcm[VC_FRAME];
	int pred = (int)(s16)(u16)(p[1] | (p[2] << 8));
	int idx = clampi(p[3], 0, 88);
	float sum = 0.0f;
	for (int i = 0; i < dl; i++) {
		pcm[2 * i]     = ima_dec(&pred, &idx, p[4 + i] & 15);
		pcm[2 * i + 1] = ima_dec(&pred, &idx, p[4 + i] >> 4);
		sum += fabsf((float)pcm[2 * i]) + fabsf((float)pcm[2 * i + 1]);
	}
	sp->last = dl > 0 ? sum / (float)(dl * 2) : 0.0f;
	sp->talkT = g_time;                       /* (their mouth moves even if this 3DS can't play sound) */
	if (!g_vc.outOK) return;
	int w = sp->next;
	ndspWaveBuf *wb = &sp->wb[w];
	if (wb->status == NDSP_WBUF_QUEUED || wb->status == NDSP_WBUF_PLAYING) return;   /* too many waiting: drop this one */
	s16 *dst = g_vc.mem + ((slot - 1) * VC_RING + w) * VC_FRAME;
	memcpy(dst, pcm, (size_t)(dl * 2) * sizeof(s16));
	sp->lvl[w] = sp->last;
	wb->data_pcm16 = dst;
	wb->nsamples = (u32)(dl * 2);
	wb->looping = false;
	wb->offset = 0;
	DSP_FlushDataCache(dst, (u32)(dl * 2 * (int)sizeof(s16)));
	ndspChnWaveBufAdd(slot - 1, wb);
	sp->next = (w + 1) % VC_RING;
	sp->lastRx = g_time;
}

/* every frame: voices from far away are quieter, voices to your left / right come from that side,
 * and a voice only starts once a couple of packets are waiting (so a slow network does not make it stutter) */
static void voice_out_update(void)
{
	const Actor *me = &g_act[0];
	const V3 rightV = v3(cosf(me->yaw), 0.0f, -sinf(me->yaw));
	for (int s = 0; s < VC_SPK; s++) {
		VcSpk *sp = &g_vc.spk[s];
		int q = 0;
		for (int w = 0; w < VC_RING; w++)
			if (sp->wb[w].status == NDSP_WBUF_QUEUED || sp->wb[w].status == NDSP_WBUF_PLAYING) q++;
		const int slot = s + 1;
		if ((q > 0 || g_time - sp->talkT < 0.5f) && g_nr[slot].used) {
			V3 d = v3sub(g_act[slot].pos, me->pos);
			float dist = v3len(d);
			float vol = 1.0f;
			if (dist > VC_NEAR) vol = 1.0f - (1.0f - VC_FLOOR) * clampf((dist - VC_NEAR) / (VC_FAR - VC_NEAR), 0.0f, 1.0f);
			if (g_nr[slot].sand != (g_zone == 3)) vol = 0.0f;          /* somebody in the sandbox can not be heard outside it (and the other way round) */
		float pan = (dist > 1.0f) ? v3dot(v3mul(d, 1.0f / dist), rightV) : 0.0f;
			float l = vol * (pan > 0.0f ? 1.0f - 0.6f * pan : 1.0f);
			float r = vol * (pan < 0.0f ? 1.0f + 0.6f * pan : 1.0f);
			if (fabsf(l - sp->mixL) > 0.02f || fabsf(r - sp->mixR) > 0.02f) {
				float mix[12];
				memset(mix, 0, sizeof(mix));
				mix[0] = l; mix[1] = r;
				ndspChnSetMix(s, mix);
				sp->mixL = l; sp->mixR = r;
			}
		}
		if (sp->buffering) {
			if (q >= VC_PREBUF || (q >= 1 && g_time - sp->lastRx > 0.12f)) { ndspChnSetPaused(s, false); sp->buffering = false; }
		} else if (q == 0) {
			ndspChnSetPaused(s, true);
			sp->buffering = true;
		}
	}
}

/* how wide everybody's eyes and mouth are: yours from your mic, the others from the sound that is playing right now */
static void voice_faces(void)
{
	for (int e = 0; e < NUM_ACTORS; e++) {
		float lvl = 0.0f;
		if (e == 0) {
			if (g_vc.micRun && g_vc.sending) lvl = g_vc.level;
		} else {
			const VcSpk *sp = &g_vc.spk[e - 1];
			if (g_vc.outOK) {
				for (int w = 0; w < VC_RING; w++)
					if (sp->wb[w].status == NDSP_WBUF_PLAYING) lvl = sp->lvl[w];
			} else if (g_time - sp->talkT < 0.12f) lvl = sp->last;
		}
		const float t = clampf((lvl - VC_FACE_QUIET) / (VC_FACE_YELL - VC_FACE_QUIET), 0.0f, 1.0f);
		g_act[e].talk += (t - g_act[e].talk) * (t > g_act[e].talk ? 0.6f : 0.25f);   /* opens fast, closes softer */
	}
}

/* once per rendered frame while online */
static void voice_frame(void)
{
	if (!g_vc.on) return;
	if (g_vc.micOK) {
		voice_mic_run(!g_vcMuted);
		if (g_vc.micRun) voice_capture();
	}
	if (g_vc.outOK) voice_out_update();
	voice_faces();
}

/* the server's world snapshot: players present, round clock, who is the monster, who is alive, poses */
static void net_on_snapshot(const u8 *m, int len)
{
	if (len < 13 || g_net.myId < 0 || g_net.myId >= NUM_ACTORS) return;
	int phase = m[1] & 3;
	int round = m[2] | (m[3] << 8);
	int monId = m[4];
	bool monWon = (m[5] & 1) != 0;
	float left = (float)(m[6] | (m[7] << 8)) * 0.1f;
	int presentM = m[8], aliveM = m[9], seed = m[10], cnt = m[11];
	{                                                    /* the extra bytes at the end: map, voting, vote counts */
		int xo = 13 + cnt * (1 + POSE_LEN);
		if (xo + 4 <= len && m[xo] == 0x58) {
			g_net.map = m[xo + 1] & 1;
			g_net.voting = (m[xo + 1] & 2) != 0;
			g_net.roundsLeft = (m[xo + 1] >> 2) & 7;
			g_net.votes[0] = m[xo + 2];
			g_net.votes[1] = m[xo + 3];
			g_net.sandMask = (xo + 5 <= len) ? m[xo + 4] : 0;
		}
		if (!g_net.voting) g_net.myVote = 0;
	}
	int playM = m[12];                                   /* who walked into the portal */
	bool first = !g_net.gotSnap;
	const bool inGame = (phase != 0) && (((playM >> g_net.myId) & 1) != 0);       /* you are inside a round */
	g_net.playMask = playM;
	g_net.queued = ((playM >> g_net.myId) & 1) != 0;
	g_net.nQueued = 0;
	for (int i = 0; i < 8; i++) if ((playM >> i) & 1) g_net.nQueued++;

	/* who is here */
	g_net.nPlayers = 0;
	for (int id = 0; id < NUM_ACTORS; id++) {
		bool here = ((presentM >> id) & 1) != 0;
		if (here) g_net.nPlayers++;
		if (id == g_net.myId) continue;
		int slot = net_slot_of(id);
		if (here && slot < 0) net_add_remote(id);
		else if (!here && slot >= 0) net_drop_remote(slot);
	}

	/* you go into the round (backrooms) or come back out of it (hangout) */
	if (first || (inGame && round != g_net.round) || inGame != g_net.inGame) {
		g_net.round = round;
		g_net.inGame = inGame;
		net_begin_round(round, monId, seed, aliveM, inGame);
	}
	g_net.round = round;
	g_net.gotSnap = true;

	/* the round clock */
	static const int k_phaseMap[4] = { PH_WAIT, PH_INTERMISSION, PH_RUNNING, PH_END };
	int np = k_phaseMap[phase];
	if (g_zone != 3 && np != g_phase) {
		if (np == PH_END) { if (inGame) end_round(monWon); else g_phase = np; }      /* only the people in the round get a result */
		else {
			g_phase = np;
			if (np == PH_RUNNING && inGame && g_act[0].alive) set_msg(g_act[0].monster ? "GO! CATCH THEM ALL" : "GO! RUN!", 120);
		}
	}
	if (g_zone != 3 && g_phase == np) g_phaseT = left;

	/* who you can see: only the players in the same place as you (hangout or round).  In a round the dead stay dead. */
	for (int e = 0; e < NUM_ACTORS; e++) {
		int id = net_id_of_slot(e);
		if (id >= 8 || (e > 0 && !g_nr[e].used)) continue;
		if (e > 0) g_nr[e].sand = ((g_net.sandMask >> id) & 1) != 0;
		bool theirIn = (phase != 0) && (((playM >> id) & 1) != 0);
		if (e > 0 && theirIn != inGame) { g_act[e].alive = false; g_nr[e].fresh = true; continue; }      /* somewhere else: hidden */
		if (inGame) { if (!((aliveM >> id) & 1) && g_act[e].alive) g_act[e].alive = false; }
		else if (e > 0) {                                                       /* only the people in the same place as you */
			bool want = (g_nr[e].sand == (g_zone == 3)) && !(g_zone == 3 && (g_nr[e].dead || g_time < g_nr[e].noRevive));
			if (!want) g_act[e].alive = false;
			else if (!g_act[e].alive) { g_act[e].alive = true; g_nr[e].fresh = true; }
		}              /* back in the hangout */
	}

	/* everybody's pose */
	int off = 13;
	for (int i = 0; i < cnt; i++) {
		if (off + 1 + POSE_LEN > len) break;
		int slot = net_slot_of(m[off]);
		if (slot > 0) net_apply_pose(slot, m + off + 1);
		off += 1 + POSE_LEN;
	}

	if (g_scene == SC_CONNECT) { g_scene = SC_GAME; g_menuNote[0] = 0; voice_start(); }
}

/* one message from the server */
static void net_handle(const u8 *m, int len)
{
	if (len < 1) return;
	switch (m[0]) {
	case 'W':                                          /* welcome: here is your id */
		if (len >= 3 && m[1] < NUM_ACTORS) { g_net.myId = m[1]; g_net.welcomed = true; g_online = true; }
		if (len >= 4) {
			g_net.latest = m[3];
			if (g_net.latest > GAME_VERSION) set_msg("NEW UPDATE AVAILABLE - PAUSE > UPDATE", 300);
		}
		break;
	case 'n':                                          /* the server's answer: 0 ok, 1 taken, 2 not allowed, 3 try again.  Then the name that is yours */
		if (len >= 2 && m[1] != 3) {
			g_net.nameDone = true;
			name_clean(g_playerName, sizeof(g_playerName), (const char *)m + 2, len - 2);
			name_save();
			if (m[1] == 1) set_msg("NAME TAKEN - PICK ANOTHER", 300);
			else if (m[1] == 2) set_msg("NAME NOT ALLOWED - PICK ANOTHER", 300);
		}
		break;
	case 'a':                                          /* who is your friend: one byte per server id */
		if (len >= 1 + NUM_ACTORS) {
			for (int i = 0; i < NUM_ACTORS; i++) {
				if (m[1 + i] == 2 && g_net.rel[i] != 2) set_msg("FRIEND REQUEST - PAUSE > FRIENDS", 240);
				g_net.rel[i] = m[1 + i];
			}
		}
		break;
	case 'F':
		g_net.full = true;
		break;
	case 'T':
		if (g_net.welcomed) net_on_snapshot(m, len);
		break;
	case 'R':                                          /* somebody was torn apart */
		if (len >= 3 && g_net.gotSnap) {
			int vs = net_slot_of(m[1]), bs = net_slot_of(m[2]);
			if (vs >= 0 && bs >= 0 && g_act[vs].alive) {
				V3 away = v3norm(v3sub(g_act[vs].pos, g_act[bs].pos));
				g_nr[vs].noRevive = g_time + 0.8f;
				if (len >= 4 && m[3] == 1) smash_actor(vs, bs, away);       /* hammer */
				else rip_actor(vs, bs, away);
			}
		}
		break;
	case 'H':                                          /* the monster threw somebody */
		if (len >= 8 && g_net.gotSnap && m[1] == g_net.myId && g_act[0].alive) {
			Actor *me = &g_act[0];
			if ((s16)(u16)(m[2] | (m[3] << 8)) == 32766) {           /* not a throw: the hammer hit me but did not kill */
				V3 away = (g_monster > 0) ? v3norm(v3sub(me->pos, g_act[g_monster].pos)) : v3(0, 0, 1);
				hammer_hurt(0, away, (float)m[4] * 0.01f);
				break;
			}
			if ((s16)(u16)(m[2] | (m[3] << 8)) == 32767) {           /* not a throw: the monster ripped off one or both of my arms */
				V3 away = (g_monster > 0) ? v3norm(v3sub(me->pos, g_act[g_monster].pos)) : v3(0, 0, 0);
				for (int q = 0; q < 2; q++) if ((m[4] >> q) & 1) arm_off(0, q, shoulder_pos(me, q), away);
				break;
			}
			me->holder = -1;
			me->tear = 0.0f;
			me->vel = v3(get_i16(m + 2, 100.0f), get_i16(m + 4, 100.0f), get_i16(m + 6, 100.0f));
			me->fly = THROW_FLY_T;
			me->stun = 0.0f;
			g_net.holdGrace = 0.5f;
			for (int s = 1; s < NUM_ACTORS; s++) g_nr[s].holdsMe = 0;
			g_shake = fmaxf(g_shake, 0.35f);
		}
		break;
	case 'V':                                          /* voice from another player: id seq predictor index data... */
		if (len >= 7 && m[5] == 0xFF) { net_name_recv(m[1], m + 6, len - 6); break; }      /* ... or a player's name */
		if (len >= 7 && g_vc.on) {
			int vs = net_slot_of(m[1]);
			if (vs > 0) voice_receive(vs, m + 2, len - 2);
		}
		break;
	case 'B':
		net_ball_recv(m, len);
		break;
	case 'p':
		if (len >= 3 && (u16)(m[1] | (m[2] << 8)) == g_net.pingSeq) {
			g_net.ping = (int)(osGetTime() - g_net.pingSentAt);
			if (g_net.ping < 0) g_net.ping = 0;
		}
		break;
	default: break;
	}
}

static void net_pump(void)
{
	NetMsg m;
	for (int guard = 0; guard < 60 && nt_pop(&m); guard++) net_handle(m.d, m.len);
}

/* walk through a sandbox door: into the sandbox (in = true) or back to the hangout */
static void sandbox_go(bool in)
{
	Actor *me = &g_act[0];
	for (int h = 0; h < 2; h++) release_hand(me, h);
	grab_clear();
	g_net.inSandbox = in;
	g_zone = in ? 3 : 1;
	memset(g_gib, 0, sizeof(g_gib)); gore_clear();
	memset(g_half, 0, sizeof(g_half));
	balls_reset();
	me->monster = false; me->alive = true;
	me->armOff[0] = me->armOff[1] = false;
	me->dmg = 0.0f; me->hamBlood = 0.0f; me->bleed = 0.0f; me->gore = 0.0f;
	g_hurt = 0.0f; g_catcher = -1; g_deadT = 0.0f;
	place_actor_pos(0, in ? sandbox_spawn(g_net.myId) : lobby_spawn(g_net.myId));
	g_phase = in ? PH_RUNNING : PH_WAIT;                     /* the sandbox has no rounds: grabbing and the hammer always work */
	g_phaseT = 0.0f;
	for (int e = 1; e < NUM_ACTORS; e++)
		if (g_nr[e].used) { g_act[e].alive = false; g_nr[e].fresh = true; }       /* the next snapshot shows who is here */
	if (in && g_net.queued) { u8 jm[2] = { 'G', 0 }; nt_send_event(jm, 2); }       /* going to the sandbox leaves the monster queue */
	{ u8 sm[2] = { 'S', (u8)(in ? 1 : 0) }; nt_send_event(sm, 2); }
	g_net.sendT = 0.0f;
	set_msg(in ? "SANDBOX" : "HANGOUT", 70);
}

/* come back to life (or start over) at the sandbox spawn */
static void sandbox_respawn(void)
{
	Actor *a = &g_act[0];
	for (int h = 0; h < 2; h++) release_hand(a, h);
	grab_clear();
	a->alive = true;
	a->armOff[0] = a->armOff[1] = false;
	a->dmg = 0.0f; a->hamBlood = 0.0f; a->bleed = 0.0f; a->gore = 0.0f; a->injured = false;
	g_hurt = 0.0f; g_catcher = -1; g_deadT = 0.0f;
	place_actor_pos(0, sandbox_spawn(g_net.myId));
	g_net.sendT = 0.0f;
}

/* once per rendered frame while online: send our pose 15x/s and a ping every second */
static void net_frame(float dt)
{
	if (g_nt.state != NETS_ONLINE || g_net.myId < 0 || !g_net.gotSnap) return;
	voice_frame();
	if (g_net.holdGrace > 0.0f) g_net.holdGrace -= dt;
	if (g_net.armIgnore > 0.0f) g_net.armIgnore -= dt;
	g_net.nameT -= dt;
	if (!g_net.nameDone && g_net.nameT <= 0.0f) { g_net.nameT = 3.0f; net_send_name(); }       /* ask until the server answers */
	g_net.sendT -= dt;
	if (g_net.sendT <= 0.0f) { g_net.sendT = 1.0f / 15.0f; net_send_my_pose(); net_send_balls(); }
	if (g_zone == 1 && g_act[0].alive) {                         /* the portal to the monster game */
		const Actor *me = &g_act[0];
		float dx = me->pos.x - PORTAL_X, dz = me->pos.z - PORTAL_Z;
		bool inside = (dx * dx + dz * dz < PORTAL_RADIUS * PORTAL_RADIUS) && me->pos.y < 3.0f;
		if (inside && !g_net.portalWas) {                        /* stepping in = join the queue, stepping in again = leave it */
			if (g_phase != PH_WAIT && g_phase != PH_END) { }
			else {
				u8 jm[2] = { 'G', (u8)(g_net.queued ? 0 : 1) };
				nt_send_event(jm, 2);
				set_msg(g_net.queued ? "LEFT THE QUEUE" : "JOINING MONSTER TAG...", 120);
			}
		}
		g_net.portalWas = inside;
	}
	if ((g_zone == 1 || g_zone == 3) && g_act[0].alive) {         /* the doors between the hangout and the sandbox */
		const Actor *me = &g_act[0];
		float dx = me->pos.x - (g_zone == 1 ? SBX_PX : SBX_EX);
		float dz = me->pos.z - (g_zone == 1 ? SBX_PZ : SBX_EZ);
		bool inside = (dx * dx + dz * dz < SBX_RADIUS * SBX_RADIUS) && me->pos.y < 3.0f;
		bool was = g_net.sbxWas;
		g_net.sbxWas = inside;
		if (inside && !was) sandbox_go(g_zone == 1);
	}
	g_net.pingT -= dt;
	if (g_net.pingT <= 0.0f) {
		g_net.pingT = 1.0f;
		g_net.pingSeq++;
		g_net.pingSentAt = osGetTime();
		u8 m[3] = { 'p', (u8)(g_net.pingSeq & 255), (u8)(g_net.pingSeq >> 8) };
		nt_send_event(m, 3);
	}
}

/* the round clock while online: the server decides, we only count down between snapshots */
static void net_round_tick(void)
{
	if (g_phaseT > 0.0f) g_phaseT -= DT;
	if (g_phase == PH_RUNNING && !g_act[0].alive) g_deadT += DT;
}

/* every 30 seconds you stay alive as a runner in a running round = a little XP */
static void pass_tick(void)
{
	const Actor *me = &g_act[0];
	bool in = g_scene == SC_GAME && g_phase == PH_RUNNING && me->alive && !me->monster && (!g_online || g_net.inGame);
	if (!in) { g_pass.surviveT = 0.0f; return; }
	g_pass.surviveT += DT;
	if (g_pass.surviveT >= XP_SURVIVE_T) { g_pass.surviveT -= XP_SURVIVE_T; pass_xp(XP_SURVIVE); }
}

/* One fixed 1/60 s world step: player input in, everything else follows. */
static void update_game(const GameInput *in, float dyaw, float dpitch)
{
	g_time += DT;
	for (int e = 0; e < NUM_ACTORS; e++) {
		Actor *a = &g_act[e];
		if (!a->alive) continue;
		GameInput gi;
		float dy = 0.0f, dp = 0.0f;
		if (e == 0) { gi = *in; dy = dyaw; dp = dpitch; }
		else if (g_online) { net_remote_step(e); continue; }          /* other players: follow the network */
		else        { bot_think(e, &gi, &dy); }
		actor_step(e, &gi, dy, dp);
	}
	if (g_online) net_follow_holder();                                  /* held by another player's monster */
	balls_update(in);
	parts_update(in);                                                   /* loose body parts the monster carries and throws */                                                   /* the hangout footballs */
	{                                                  /* the most stretched held person drives the rubber squeak */
		float amt = 0.0f;
		for (int e = 0; e < NUM_ACTORS; e++) {
			const Actor *a = &g_act[e];
			if (!a->alive || a->holder < 0 || a->stretch < 1.04f) continue;
			float t = clampf((a->stretch - 1.04f) / 1.6f, 0.0f, 1.0f);
			if (t > amt) { amt = t; g_sfxStretchPos = a->pos; }
		}
		g_sfxStretchAmt = amt;
	}
	gibs_update();
	halves_update();
	arms_bleed();
	if (g_online) net_round_tick(); else round_update();
	if (g_online && g_zone == 3 && !g_act[0].alive && g_deadT > 3.0f) sandbox_respawn();      /* the sandbox: you come back after 3 seconds */
	if (g_act[0].alive && g_act[0].holder >= 0) {        /* you are being held */
		g_hurt = fmaxf(g_hurt, g_act[0].tear);
		g_shake = fmaxf(g_shake, 0.1f + 0.4f * g_act[0].tear);
	}
	g_slap = fmaxf(0.0f, g_slap - 3.0f * DT);
	g_splat = fmaxf(0.0f, g_splat - 0.5f * DT);
	if (g_coinPop > 0.0f) g_coinPop -= DT;
	if (g_xpPop > 0.0f) g_xpPop -= DT;
	if (g_tierPop > 0.0f) g_tierPop -= DT;
	pass_tick();
	if (!(g_act[0].alive && g_act[0].holder >= 0) && g_act[0].alive) g_hurt = fmaxf(0.0f, g_hurt - 0.9f * DT);
	g_shake = fmaxf(0.0f, g_shake - 2.5f * DT);
	if (g_msgTimer > 0) g_msgTimer--;
}

static void reset_player(void)       /* pause menu RESPAWN (offline only: online it would let people teleport) */
{
	if (g_online) return;
	Actor *a = &g_act[0];
	if (!a->alive || a->holder >= 0) return;
	for (int h = 0; h < 2; h++) release_hand(a, h);          /* never leave somebody stuck in a hand that is gone */
	place_actor(0, g_spawnNode);
}

/* ---------------------------------------------------------------------------
 *  Gyroscope handling + calibration wizard
 * ------------------------------------------------------------------------- */
static int   g_yawAxis = 2, g_pitchAxis = 1;     /* 0=x 1=y 2=z of angularRate */
static float g_yawSign = 1.0f, g_pitchSign = 1.0f;
static int   g_calStage = 0;                     /* 0 idle, 1 yaw, 2 pitch */
static bool  g_calPending = false;               /* wizard starts once the sensor is re-zeroed */
static float g_calTimer = 0.0f;
static float g_calSum[3];
static char  g_calMsg[48] = "";
static float g_gyroBias[3];                      /* resting offset of the sensor */
static float g_gyroC[3];                         /* bias-corrected raw rates (shown on the HUD) */

/* The sensor can output junk for a moment after it is switched on and every
 * unit has a small resting offset.  If that offset is not removed the camera
 * slowly turns by itself, so: ignore the first second, then average a still
 * second to learn the offset, and keep re-learning it whenever the 3DS rests. */
#define GYRO_WARMUP    60        /* frames ignored right after enabling the sensor   */
#define GYRO_COLLECT   60        /* frames averaged to find the resting offset       */
#define GYRO_STILL     40.0f     /* max raw spread allowed while zeroing             */
#define GYRO_TRACK_N   30        /* frames in the "is it resting?" window            */
#define GYRO_TRACK_SPREAD 14.0f  /* raw spread that still counts as resting          */
#define GYRO_TRACK_MAX 60.0f     /* never track away from the offset by more than this */
static int   g_gyroState = 0;                    /* 0 warm-up, 1 zeroing, 2 running */
static int   g_gyroCount = 0, g_gyroTries = 0, g_gNonZero = 0;
static float g_gSum[3], g_gMin[3], g_gMax[3];
static float g_ring[GYRO_TRACK_N][3];
static int   g_ringPos = 0, g_ringFill = 0;

static int best_axis(const float s[3], int exclude, float *val)
{
	int best = -1;
	float bv = 0.0f;
	for (int i = 0; i < 3; i++) {
		if (i == exclude) continue;
		if (best < 0 || fabsf(s[i]) > fabsf(bv)) { best = i; bv = s[i]; }
	}
	*val = bv;
	return best;
}

static void gyro_collect_reset(void)
{
	g_gyroCount = 0; g_gNonZero = 0;
	for (int i = 0; i < 3; i++) { g_gSum[i] = 0.0f; g_gMin[i] = 1e9f; g_gMax[i] = -1e9f; }
}

static void gyro_begin_zero(void)
{
	g_gyroState = 0; g_gyroCount = 0; g_gyroTries = 0;
	g_ringPos = 0; g_ringFill = 0;
}

/* Calibration wizard: re-zero first, then 2 quick gestures (turn left, tilt up) */
static void start_calibration(void)
{
	g_calPending = true;
	g_calStage = 0;
	gyro_begin_zero();
}

/* raw = gyro axes (x,y,z) in raw units.  Outputs this frame's look change in radians. */
static void process_gyro(const float raw[3], float *dyaw, float *dpitch)
{
	*dyaw = 0.0f;
	*dpitch = 0.0f;

	if (g_gyroState == 0) {                                   /* warm-up */
		snprintf(g_calMsg, sizeof(g_calMsg), "GYRO: HOLD STILL...");
		if (++g_gyroCount >= GYRO_WARMUP) { g_gyroState = 1; gyro_collect_reset(); }
		return;
	}
	if (g_gyroState == 1) {                                   /* learn the resting offset */
		snprintf(g_calMsg, sizeof(g_calMsg), "GYRO: HOLD STILL...");
		for (int i = 0; i < 3; i++) {
			g_gSum[i] += raw[i];
			if (raw[i] < g_gMin[i]) g_gMin[i] = raw[i];
			if (raw[i] > g_gMax[i]) g_gMax[i] = raw[i];
		}
		if (raw[0] != 0.0f || raw[1] != 0.0f || raw[2] != 0.0f) g_gNonZero++;
		if (++g_gyroCount >= GYRO_COLLECT) {
			bool still = g_gNonZero >= GYRO_COLLECT / 2;      /* sensor really delivering data */
			for (int i = 0; i < 3; i++)
				if (g_gMax[i] - g_gMin[i] > GYRO_STILL) still = false;
			if (!still && ++g_gyroTries < 8) { gyro_collect_reset(); return; }
			for (int i = 0; i < 3; i++) g_gyroBias[i] = g_gSum[i] / (float)g_gyroCount;
			g_gyroState = 2;
			g_calMsg[0] = 0;
			set_msg(still ? "GYRO ZEROED" : "GYRO: NO STEADY SIGNAL", 120);
			if (g_calPending) {
				g_calPending = false;
				g_calStage = 1; g_calTimer = 2.0f;
				memset(g_calSum, 0, sizeof(g_calSum));
			}
		}
		return;
	}

	/* running: keep re-learning the offset while the 3DS is resting */
	g_ring[g_ringPos][0] = raw[0]; g_ring[g_ringPos][1] = raw[1]; g_ring[g_ringPos][2] = raw[2];
	g_ringPos = (g_ringPos + 1) % GYRO_TRACK_N;
	if (g_ringFill < GYRO_TRACK_N) g_ringFill++;
	if (g_ringFill == GYRO_TRACK_N && g_calStage == 0) {
		float mean[3];
		bool resting = true;
		for (int i = 0; i < 3; i++) {
			float lo = 1e9f, hi = -1e9f, sum = 0.0f;
			for (int k = 0; k < GYRO_TRACK_N; k++) {
				float v = g_ring[k][i];
				if (v < lo) lo = v;
				if (v > hi) hi = v;
				sum += v;
			}
			mean[i] = sum / (float)GYRO_TRACK_N;
			if (hi - lo > GYRO_TRACK_SPREAD || fabsf(mean[i] - g_gyroBias[i]) > GYRO_TRACK_MAX) resting = false;
		}
		if (resting)
			for (int i = 0; i < 3; i++) g_gyroBias[i] += (mean[i] - g_gyroBias[i]) * 0.05f;
	}

	float c[3], dps[3];
	for (int i = 0; i < 3; i++) {
		c[i] = raw[i] - g_gyroBias[i];
		g_gyroC[i] = c[i];
		dps[i] = c[i] / GYRO_RAW_PER_DPS;
		if (fabsf(dps[i]) < GYRO_DEADZONE_DPS) dps[i] = 0.0f;
	}

	if (g_calStage != 0) {
		for (int i = 0; i < 3; i++) g_calSum[i] += c[i];
		g_calTimer -= DT;
		if (g_calStage == 1)
			snprintf(g_calMsg, sizeof(g_calMsg), "CAL 1/2: TURN 3DS LEFT  %.1f", g_calTimer > 0 ? g_calTimer : 0.0f);
		else
			snprintf(g_calMsg, sizeof(g_calMsg), "CAL 2/2: TILT 3DS UP    %.1f", g_calTimer > 0 ? g_calTimer : 0.0f);
		if (g_calTimer <= 0.0f) {
			float val;
			int ax = best_axis(g_calSum, g_calStage == 2 ? g_yawAxis : -1, &val);
			if (ax < 0 || fabsf(val) < 3000.0f) {
				g_calStage = 0;
				g_calMsg[0] = 0;
				set_msg("CAL FAILED - move more, retry", 180);
			} else if (g_calStage == 1) {
				g_yawAxis = ax; g_yawSign = signf(val);
				g_calStage = 2; g_calTimer = 2.0f;
				memset(g_calSum, 0, sizeof(g_calSum));
			} else {
				char t[40];
				g_pitchAxis = ax; g_pitchSign = signf(val);
				g_calStage = 0;
				g_calMsg[0] = 0;
				snprintf(t, sizeof(t), "CAL OK  yaw=%c pitch=%c", 'x' + g_yawAxis, 'x' + g_pitchAxis);
				set_msg(t, 180);
			}
		}
		return;
	}
	float sens = st_gyro();
	*dyaw   = g_yawSign   * dps[g_yawAxis]   * sens * DT * DEG2RAD;
	*dpitch = g_pitchSign * dps[g_pitchAxis] * sens * DT * DEG2RAD;
}


/* ---------------------------------------------------------------------------
 *  2D drawing: pixel-font text and rectangles, batched into dynamic vertex
 *  buffers.  The top screen HUD sits on the zero-parallax plane (so it is flat
 *  in 3D); the bottom screen UI is drawn the same way with a mono camera.
 * ------------------------------------------------------------------------- */
typedef struct { float r, g, b, a; } Col;
typedef struct { Vertex *v; int n, cap; } VBuf;
static VBuf g_hudB, g_uiB;

static const Col C_WHITE  = { 1.00f, 1.00f, 1.00f, 1.0f };
static const Col C_CREAM  = { 0.96f, 0.91f, 0.72f, 1.0f };
static const Col C_YELLOW = { 1.00f, 0.86f, 0.25f, 1.0f };
static const Col C_RED    = { 0.95f, 0.14f, 0.10f, 1.0f };
static const Col C_GREEN  = { 0.35f, 0.90f, 0.40f, 1.0f };
static const Col C_GREY   = { 0.62f, 0.60f, 0.54f, 1.0f };
static const Col C_BLACK  = { 0.00f, 0.00f, 0.00f, 0.85f };
static const Col C_PANEL  = { 0.17f, 0.15f, 0.09f, 1.0f };
static const Col C_PANEL2 = { 0.26f, 0.22f, 0.10f, 1.0f };
static const Col C_HDR    = { 0.12f, 0.10f, 0.05f, 1.0f };

static void vb_init(VBuf *b, int start, int cap) { b->v = g_vbo + start; b->n = 0; b->cap = cap; }

static void vb_quad(VBuf *b, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, Col c)
{
	if (b->n + 6 > b->cap) return;
	/* PICA200 textures are stored upside-down: V = 0 is the BOTTOM row of the
	 * atlas.  The font/solid-cell UVs above are written top-down, so flip V here. */
	v0 = 1.0f - v0;
	v1 = 1.0f - v1;
	Vertex q[4] = {
		{ x0, y0, 0, u0, v0, c.r, c.g, c.b, c.a }, { x1, y0, 0, u1, v0, c.r, c.g, c.b, c.a },
		{ x1, y1, 0, u1, v1, c.r, c.g, c.b, c.a }, { x0, y1, 0, u0, v1, c.r, c.g, c.b, c.a }
	};
	static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
	for (int i = 0; i < 6; i++) b->v[b->n++] = q[idx[i]];
}

static void vb_rect(VBuf *b, float x, float y, float w, float h, Col c)
{
	const float t = 4.0f / 64.0f;                       /* middle of the solid font cell */
	vb_quad(b, floorf(x), floorf(y), floorf(x) + w, floorf(y) + h, t, t, t, t, c);
}

static int text_w(const char *s, int scale) { return (int)strlen(s) * 6 * scale; }

static void vb_text(VBuf *b, float x, float y, int scale, const char *s, Col c)
{
	float px = floorf(x), py = floorf(y);
	for (; *s; s++, px += 6.0f * (float)scale) {
		int cell = font_cell(*s);
		if (cell == 1) continue;
		float u0 = (float)((cell % 8) * 8) / 64.0f, u1 = (float)((cell % 8) * 8 + 6) / 64.0f;
		float v0 = (float)((cell / 8) * 8) / 64.0f,  v1 = (float)((cell / 8) * 8 + 8) / 64.0f;
#if TEXT_FLIP_V
		float t = v0; v0 = v1; v1 = t;
#endif
		vb_quad(b, px, py, px + 6.0f * (float)scale, py + 8.0f * (float)scale, u0, v0, u1, v1, c);
	}
}

static void vb_text_sh(VBuf *b, float x, float y, int scale, const char *s, Col c)
{
	float o = (scale >= 3) ? 2.0f : 1.0f;
	vb_text(b, x + o, y + o, scale, s, C_BLACK);
	vb_text(b, x, y, scale, s, c);
}

static void vb_text_c(VBuf *b, float cx, float y, int scale, const char *s, Col c, bool shadow)
{
	float x = cx - (float)text_w(s, scale) * 0.5f;
	if (shadow) vb_text_sh(b, x, y, scale, s, c); else vb_text(b, x, y, scale, s, c);
}

static void vb_bar(VBuf *b, float x, float y, float w, float h, float frac, Col fill)
{
	vb_rect(b, x - 1, y - 1, w + 2, h + 2, C_BLACK);
	vb_rect(b, x, y, w, h, C_PANEL);
	if (frac > 0.0f) vb_rect(b, x, y, w * clampf(frac, 0.0f, 1.0f), h, fill);
}

static void vb_flush(const VBuf *b, int start)
{
	if (b->n > 0) GSPGPU_FlushDataCache(g_vbo + start, (u32)(sizeof(Vertex) * (size_t)b->n));
}

/* voice chat on the top screen: your mic state + who is talking */
static void voice_hud(VBuf *b)
{
	if (!g_vc.on) return;
	const char *t;
	Col c;
	if (!g_vc.micOK)     { t = "NO MIC"; c = C_GREY; }
	else if (g_vcMuted)  { t = "MIC MUTED"; c = C_RED; }
	else if (g_vc.sending) { t = "MIC: TALKING"; c = C_GREEN; }
	else                 { t = "MIC ON"; c = C_CREAM; }
	vb_text_sh(b, 8, 206, 1, t, c);
	if (g_vc.micOK && !g_vcMuted) vb_bar(b, 8, 217, 70, 5, g_vc.level / 2500.0f, g_vc.sending ? C_GREEN : C_GREY);
	if (!g_vc.outOK) vb_text_sh(b, 8, 196, 1, "NO SOUND (DSPFIRM)", C_YELLOW);
	char buf[64];
	int n = snprintf(buf, sizeof(buf), "TALKING:");
	bool any = false;
	for (int s = 0; s < VC_SPK; s++)
		if (g_time - g_vc.spk[s].talkT < 0.4f && g_nr[s + 1].used && n < (int)sizeof(buf) - 8) {
			n += snprintf(buf + n, sizeof(buf) - (size_t)n, " P%d", net_id_of_slot(s + 1) + 1);
			any = true;
		}
	if (any) vb_text_sh(b, 392.0f - (float)text_w(buf, 1), 40, 1, buf, C_YELLOW);
}

/* ---------------------------------------------------------------------------
 *  Top-screen HUD
 * ------------------------------------------------------------------------- */
/* top screen while the shop is open: the camera shows your gorilla, this is the text on top */
static void shop_hud_build(VBuf *b)
{
	char buf[96];
	vb_text_c(b, 200, 6, 3, "COSMETICS SHOP", C_YELLOW, true);
	snprintf(buf, sizeof(buf), "YOU HAVE %u COINS", (unsigned)g_wal.coins);
	vb_text_c(b, 200, 34, 2, buf, C_WHITE, true);
	if (g_shopMsgT > 0) vb_text_c(b, 200, 58, 2, g_shopMsg, C_GREEN, true);
	const int worn = (g_shopTab == CS_HAT) ? g_wal.hat : g_wal.face;
	if (g_shopSel == 0) {
		vb_text_c(b, 200, 172, 2, "NOTHING", C_WHITE, true);
		vb_text_c(b, 200, 194, 1, "NO ITEM IN THIS SLOT", C_GREY, true);
		vb_text_c(b, 200, 208, 1, worn ? "PRESS A TO TAKE OFF WHAT YOU WEAR" : "YOU WEAR NOTHING HERE", C_CREAM, true);
	} else {
		int id = cos_id(g_shopTab, g_shopSel);
		const CosDef *cd = &k_cos[id];
		vb_text_c(b, 200, 172, 2, cd->name, C_WHITE, true);
		vb_text_c(b, 200, 194, 1, cd->desc, C_GREY, true);
		if (cos_owned(id)) {
			vb_text_c(b, 200, 208, 1, worn == g_shopSel ? "YOU WEAR THIS - PRESS A TO TAKE IT OFF" : "YOU OWN THIS - PRESS A TO WEAR IT", C_GREEN, true);
		} else {
			if (cd->price <= 0) vb_text_c(b, 200, 208, 1, "GILLA PASS REWARD - UNLOCK IT IN THE PASS (PAUSE MENU)", C_YELLOW, true);
			else {
				snprintf(buf, sizeof(buf), "PRICE %d COINS - PRESS A TO BUY", cd->price);
				vb_text_c(b, 200, 208, 1, buf, g_wal.coins >= (u32)cd->price ? C_YELLOW : C_RED, true);
			}
		}
	}
}

static void hud_build(void)
{
	VBuf *b = &g_hudB;
	vb_init(b, g_hudStart, HUD_VERTS);
	const Actor *me = &g_act[0];
	bool dead = !me->alive;
	if (g_shopOpen) { shop_hud_build(b); vb_flush(b, g_hudStart); return; }
	if (g_hideUI && !g_paused) { vb_flush(b, g_hudStart); return; }          /* UI hidden: nothing on the top screen */
	int secs = (int)ceilf(g_phaseT);
	if (secs < 0) secs = 0;
	char buf[64];

	const bool hang = g_online && (g_zone == 1 || g_zone == 3);                  /* in the hangout or the sandbox: no round, no timer */
	const bool watching = dead && g_online && g_catcher < 0;      /* online: you joined during a round and just watch */
	if (dead && !watching) vb_rect(b, 0, 0, 400, 240, (Col){ 0.30f, 0.0f, 0.0f, 0.38f });

	/* top bar: role, timer, runners */
	const char *role = hang ? (g_zone == 3 ? "SANDBOX" : "HANGOUT") : (dead ? "SPECTATING" : (g_phase == PH_WAIT ? "LOBBY" : (me->monster ? "YOU: MONSTER" : "YOU: RUNNER")));
	vb_text_sh(b, 8, 8, 2, role, hang ? C_CREAM : (dead ? C_GREY : (g_phase == PH_WAIT ? C_CREAM : (me->monster ? C_RED : C_GREEN))));
	if (g_phase == PH_RUNNING && !hang) {
		snprintf(buf, sizeof(buf), "%d:%02d", secs / 60, secs % 60);
		vb_text_c(b, 200, 6, 3, buf, secs <= 10 ? C_RED : C_WHITE, true);
	}
	if (!hang) {
		snprintf(buf, sizeof(buf), "RUNNERS %d", count_runners());
		vb_text_sh(b, 392.0f - (float)text_w(buf, 2), 8, 2, buf, C_CREAM);
		snprintf(buf, sizeof(buf), "ROUND %d%s%s", g_round, g_online ? "  " : "", g_online ? k_mapNames[g_net.map & 1] : "");
		vb_text_sh(b, 8, 28, 1, buf, C_GREY);
	}
	snprintf(buf, sizeof(buf), "COINS %u", (unsigned)g_wal.coins);                    /* your coins */
	vb_text_sh(b, 8, hang ? 28 : 38, 1, buf, C_YELLOW);
	if (!dead && (g_grabTog[0] || g_grabTog[1])) {                                    /* which hands are set to grab */
		snprintf(buf, sizeof(buf), "GRAB ON:%s%s", g_grabTog[0] ? " LEFT" : "", g_grabTog[1] ? " RIGHT" : "");
		vb_text_sh(b, 8, hang ? 38 : 48, 1, buf, C_YELLOW);
	}
	if (!dead && (me->armOff[0] || me->armOff[1])) {                                    /* you lost an arm */
		vb_text_sh(b, 8, 58, 1, (me->armOff[0] && me->armOff[1]) ? "NO ARMS - JUMP TO HOP" : (me->armOff[0] ? "NO LEFT ARM" : "NO RIGHT ARM"), C_RED);
	}
	if (g_coinPop > 0.0f) {                                                            /* "+10 COINS" after a win or a kill */
		snprintf(buf, sizeof(buf), "+%d COINS", g_coinPopN);
		vb_text_sh(b, 392.0f - (float)text_w(buf, 2), 26, 2, buf, C_YELLOW);
	}
	if (g_xpPop > 0.0f) {                                                              /* "+15 XP" */
		snprintf(buf, sizeof(buf), "+%d XP", g_xpPopN);
		vb_text_sh(b, 392.0f - (float)text_w(buf, 2), 44, 2, buf, C_GREEN);
	}
	{                                                                                  /* Gilla Pass progress */
		int lv = pass_level();
		if (lv >= PASS_TIERS) snprintf(buf, sizeof(buf), "GILLA PASS COMPLETE");
		else snprintf(buf, sizeof(buf), "PASS TIER %d  %d/%d XP", lv, (int)(g_pass.xp % XP_PER_TIER), XP_PER_TIER);
		vb_text_sh(b, 392.0f - (float)text_w(buf, 1), 64, 1, buf, C_GREY);
	}
	if (g_tierPop > 0.0f) {
		snprintf(buf, sizeof(buf), "GILLA PASS TIER %d UNLOCKED!", g_tierPopN);
		vb_text_c(b, 200, 192, 2, buf, C_YELLOW, true);
	}
	if (g_net.latest > GAME_VERSION && !(g_phase == PH_RUNNING && !hang))
		vb_text_c(b, 200, 219, 1, "NEW UPDATE AVAILABLE - PAUSE MENU > UPDATE", C_YELLOW, true);
	snprintf(buf, sizeof(buf), "%d FPS Q%d", (int)(g_fps + 0.5f), g_quality);      /* Q0 = full detail, Q2 = the game lowered detail to keep up */
	vb_text_sh(b, 392.0f - (float)text_w(buf, 1), 230, 1, buf, g_fps < 50.0f ? C_YELLOW : C_GREY);

	/* intermission: big countdown */
	if (g_phase == PH_INTERMISSION && !hang) {
		vb_text_c(b, 200, 52, 3, "INTERMISSION", C_YELLOW, true);
		snprintf(buf, sizeof(buf), "%d", secs);
		vb_text_c(b, 200, 88, 8, buf, secs <= 3 ? C_RED : C_WHITE, true);
		if (me->monster) snprintf(buf, sizeof(buf), "YOU ARE THE MONSTER");
		else if (g_monster >= 0) {
			char nm[24];
			who_name(g_monster, nm, sizeof(nm));
			snprintf(buf, sizeof(buf), "%s IS THE MONSTER - RUN!", nm);
		} else buf[0] = 0;
		vb_text_c(b, 200, 164, 2, buf, me->monster ? C_RED : C_CREAM, true);
	}

	/* the hangout: just a place to be (the game starts only for people who walk into the portal) */
	if (hang) {
		vb_text_c(b, 200, 34, 3, g_zone == 3 ? "SANDBOX" : "HANGOUT", C_YELLOW, true);
		if (g_roomCode[0]) snprintf(buf, sizeof(buf), "PRIVATE ROOM %s - %d PLAYERS HERE", g_roomCode, g_net.nPlayers);
		else snprintf(buf, sizeof(buf), "%d PLAYERS HERE", g_net.nPlayers);
		vb_text_c(b, 200, 62, 1, buf, C_CREAM, true);
		if (g_net.queued) {
			if (g_net.voting) snprintf(buf, sizeof(buf), "VOTE FOR A MAP: BACKROOMS %d   SCHOOL %d", g_net.votes[0], g_net.votes[1]);
			else snprintf(buf, sizeof(buf), "MAP: %s", k_mapNames[g_net.map & 1]);
			vb_text_c(b, 200, 94, 1, buf, C_YELLOW, true);
		}
		if (g_net.queued) {
			if (g_net.nQueued >= 2 && g_phaseT > 0.05f) {
				snprintf(buf, sizeof(buf), "ROUND STARTS IN %d", secs);
				vb_text_c(b, 200, 78, 2, buf, C_GREEN, true);
			} else {
				vb_text_c(b, 200, 78, 1, "IN THE QUEUE - WAITING FOR MORE PLAYERS", C_GREEN, true);
			}
		}
	}

	if (hang && shop_in_zone()) {                                /* standing at the shop counter */
		vb_text_c(b, 200, 104, 2, "Y: OPEN THE SHOP", C_YELLOW, true);
		vb_text_c(b, 200, 124, 1, "SPEND YOUR COINS ON HATS AND FACE ITEMS", C_CREAM, true);
	}

	/* you died */
	if (dead) {
		if (watching) {
			vb_text_c(b, 200, 60, 5, "WATCHING", C_GREY, true);
			snprintf(buf, sizeof(buf), "YOU JOINED DURING A ROUND");
		} else {
			vb_text_c(b, 200, 60, 7, "YOU DIED", C_RED, true);
			if (g_catcher > 0) {
				char nm[24];
				who_name(g_catcher, nm, sizeof(nm));
				snprintf(buf, sizeof(buf), "TORN APART BY %s", nm);
			} else snprintf(buf, sizeof(buf), "YOU WERE TORN APART");
		}
		vb_text_c(b, 200, 130, 2, buf, C_CREAM, true);
		if (g_zone == 3) snprintf(buf, sizeof(buf), "RESPAWNING IN %d", (int)ceilf(fmaxf(3.0f - g_deadT, 0.0f)));
		else if (g_phase == PH_RUNNING) {
			if (g_online) snprintf(buf, sizeof(buf), "ROUND ENDS IN %d", secs);
			else          snprintf(buf, sizeof(buf), "ROUND ENDS IN %d", (int)ceilf(fmaxf(4.0f - g_deadT, 0.0f)));
		} else            snprintf(buf, sizeof(buf), "NEXT ROUND IN %d", secs);
		vb_text_c(b, 200, 158, 2, buf, C_GREY, true);
	} else if (g_phase == PH_END && !hang) {
		if (g_msgTimer > 0) vb_text_c(b, 200, 92, 3, g_msg, C_YELLOW, true);
		snprintf(buf, sizeof(buf), "NEXT ROUND IN %d", secs);
		vb_text_c(b, 200, 136, 2, buf, C_CREAM, true);
	} else if (g_msgTimer > 0) {
		vb_text_c(b, 200, 176, 2, g_msg, C_YELLOW, true);
	}

	/* you are being held by the monster */
	if (!dead && me->holder >= 0) {
		vb_text_c(b, 200, 70, 3, "YOU ARE BEING HELD!", C_RED, true);
		vb_bar(b, 120, 104, 160, 8, me->tear, C_RED);
	}

	/* you are the monster and hold somebody */
	if (!dead && me->monster) {
		int vi = me->hand[0].held >= 0 ? me->hand[0].held : me->hand[1].held;
		if (vi >= 0) {
			vb_bar(b, 100, 216, 200, 9, g_act[vi].tear, C_RED);
		}
	}


	if (g_online) {                                              /* connection info, bottom left */
		snprintf(buf, sizeof(buf), "ONLINE  %d PLAYERS  PING %d", g_net.nPlayers, g_net.ping);
		vb_text_sh(b, 8, 230, 1, buf, g_net.ping > 250 ? C_YELLOW : C_GREY);
		voice_hud(b);
	}
	if (g_calMsg[0]) vb_text_c(b, 200, 224, 1, g_calMsg, C_YELLOW, true);
	if (g_paused) {                                              /* the pause menu is open */
		vb_rect(b, 0, 0, 400, 240, (Col){ 0.0f, 0.0f, 0.0f, 0.55f });
		vb_text_c(b, 200, 84, 5, "PAUSED", C_YELLOW, true);
		if (g_online) vb_text_c(b, 200, 140, 1, "THE ONLINE GAME KEEPS RUNNING - YOU STAND STILL", C_CREAM, true);
	}
	vb_flush(b, g_hudStart);
}

/* ---------------------------------------------------------------------------
 *  Bottom-screen menu (touch).  Layout constants are shared by drawing + input.
 * ------------------------------------------------------------------------- */
enum { ID_ARMSPEED, ID_REACH, ID_CSBOOST, ID_DEADZONE, ID_GYRO,
       ID_SCHEME, ID_AUTORESET, ID_SWAP, ID_DPAD, ID_FOV, ID_FUR, ID_CONSOLE, ID_MOVE, ID_LOOKSPD, ID_INVY, ID_CALIB };
enum { UK_NONE, UK_SLIDER, UK_TOGGLE, UK_BUTTON };
typedef struct { int kind; const char *label; int id; int new3dsOnly; } UiItem;   /* new3dsOnly: hidden in O3DS mode */

#define UI_NPAGES   5
#define UI_TAB_Y    38
#define UI_TAB_H    24
#define UI_TAB_STEP 62
#define UI_ROW_Y0   68
#define UI_ROW_STEP 30

static const UiItem k_pages[UI_NPAGES][5] = {
	{ { UK_SLIDER, "ARM SPEED", ID_ARMSPEED, 0 }, { UK_SLIDER, "ARM REACH", ID_REACH, 0 },
	  { UK_SLIDER, "STICK BOOST", ID_CSBOOST, 1 }, { UK_SLIDER, "DEADZONE", ID_DEADZONE, 0 },
	  { UK_SLIDER, "GYRO LOOK", ID_GYRO, 0 } },
	{ { UK_TOGGLE, "MOVE STYLE", ID_MOVE, 0 }, { UK_SLIDER, "LOOK SPEED", ID_LOOKSPD, 0 },
	  { UK_TOGGLE, "LOOK Y AXIS", ID_INVY, 0 }, { UK_TOGGLE, "D-PAD TURN", ID_DPAD, 0 }, { UK_NONE, "", 0, 0 } },
	{ { UK_TOGGLE, "CONTROLS", ID_SCHEME, 0 }, { UK_TOGGLE, "ARM MODE", ID_AUTORESET, 1 },
	  { UK_TOGGLE, "STICKS", ID_SWAP, 0 }, { UK_TOGGLE, "CONSOLE", ID_CONSOLE, 0 }, { UK_NONE, "", 0, 0 } },
	{ { UK_TOGGLE, "FIELD OF VIEW", ID_FOV, 0 }, { UK_TOGGLE, "FUR COLOR", ID_FUR, 0 },
	  { UK_BUTTON, "GYRO SETUP", ID_CALIB, 0 }, { UK_NONE, "", 0, 0 }, { UK_NONE, "", 0, 0 } },
	{ { UK_NONE, "", 0, 0 }, { UK_NONE, "", 0, 0 }, { UK_NONE, "", 0, 0 }, { UK_NONE, "", 0, 0 }, { UK_NONE, "", 0, 0 } }
};
static const char *k_pageNames[UI_NPAGES] = { "ARMS", "MOVE", "CTRL", "VIEW", "HELP" };
static const char *k_schemeNames[NUM_SCHEMES] = { "DUAL-STICK", "PAD+TOUCH", "ALT-TOUCH" };

static int  g_page = 0;
static bool g_menuOpen = false;     /* only used in the touch schemes */
static int  g_touchOwner = 0;       /* 0 none, 1 arms, 2 menu         */
static int  g_touchX = 0, g_touchY = 0;

static bool ui_visible(void) { return !g_hideUI && (eff_scheme() == SCHEME_DUAL || g_menuOpen); }

/* the rows of a page that exist in the current mode (O3DS mode hides the New 3DS only ones) */
static int ui_visible_items(int page, const UiItem *out[5])
{
	int n = 0;
	for (int i = 0; i < 5; i++) {
		const UiItem *it = &k_pages[page][i];
		if (it->kind == UK_NONE) continue;
		if (it->new3dsOnly && g_o3ds) continue;
		out[n++] = it;
	}
	return n;
}

/* next control scheme; an old 3DS has no C-Stick, so DUAL-STICK is skipped there */
static int next_scheme(void)
{
	int s = base_scheme();
	do { s = (s + 1) % NUM_SCHEMES; } while (g_o3ds && s == SCHEME_DUAL);
	return s;
}

static void ui_adjust(int id, int dir)
{
	if (id == ID_CALIB) { start_calibration(); g_menuOpen = false; return; }
	if (id == ID_SCHEME) { g_set.scheme = next_scheme(); mark_dirty(); g_menuOpen = true; return; }
	int *p = setting_slot(id);
	int mx = k_setMax[id], old = *p;
	if (id <= ID_GYRO || id == ID_LOOKSPD) *p = clampi(*p + dir, 0, mx);   /* sliders clamp */
	else               *p = (*p + dir + (mx + 1)) % (mx + 1);         /* toggles cycle */
	if (*p != old) mark_dirty();
	if (id == ID_CONSOLE) { apply_console_mode(); g_menuOpen = true; }   /* keep the menu up */
	if (id == ID_MOVE) g_menuOpen = true;
}

static void ui_value(int id, char *out, size_t n)
{
	switch (id) {
	case ID_ARMSPEED: if (g_online) snprintf(out, n, "FIXED"); else snprintf(out, n, "%.2fx", st_armSpeed()); break;
	case ID_REACH:    if (g_online) snprintf(out, n, "FIXED"); else snprintf(out, n, "%.1fx", st_reach()); break;
	case ID_CSBOOST:  snprintf(out, n, "%.2fx", st_csBoost()); break;
	case ID_DEADZONE: snprintf(out, n, "%.2f", st_deadzone()); break;
	case ID_GYRO:     if (g_set.gyro == 0) snprintf(out, n, "OFF"); else snprintf(out, n, "%.2fx", st_gyro()); break;
	case ID_SCHEME:   snprintf(out, n, "%s", walk_style() ? "WALK MODE" : k_schemeNames[base_scheme()]); break;
	case ID_AUTORESET: snprintf(out, n, "%s", eff_autoReset() ? "AUTO RESET" : "MANUAL"); break;
	case ID_SWAP:     snprintf(out, n, "%s", g_set.stickSwap ? "SWAPPED" : "NORMAL"); break;
	case ID_DPAD:     snprintf(out, n, "%s", g_set.dpadMode == DPAD_SMOOTH ? "SMOOTH" : (g_set.dpadMode == DPAD_SNAP45 ? "SNAP 45" : "SNAP 90")); break;
	case ID_FOV:      snprintf(out, n, "%s", g_set.fovMode == FOV_NORMAL ? "75 NORMAL" : (g_set.fovMode == FOV_WIDE ? "95 WIDE" : "DYNAMIC")); break;
	case ID_FUR:      snprintf(out, n, "%s", (MDL_ON && g_set.furSkin == 0) ? "ORIGINAL" : k_furNames[g_set.furSkin]); break;
	case ID_CONSOLE:  snprintf(out, n, "%s", g_set.console == CONSOLE_AUTO ? (g_hwOld ? "AUTO: OLD" : "AUTO: NEW")
	                                       : (g_set.console == CONSOLE_OLD ? "OLD 3DS" : "NEW 3DS")); break;
	case ID_MOVE:     snprintf(out, n, "%s", g_set.moveStyle == MOVE_ARMS ? "ARM PUSH" : (g_set.moveStyle == MOVE_STICKS ? "STICK WALK" : "D-PAD WALK")); break;
	case ID_LOOKSPD:  snprintf(out, n, "%d", (int)(st_lookdps() + 0.5f)); break;
	case ID_INVY:     snprintf(out, n, "%s", g_set.invertY ? "INVERTED" : "NORMAL"); break;
	default:          snprintf(out, n, "TAP TO START"); break;
	}
}

/* tap at pixel (px,py) while the menu is visible */
static void ui_tap(int px, int py)
{
	if (py >= UI_TAB_Y && py < UI_TAB_Y + UI_TAB_H + 4) {
		int t = (px - 6) / UI_TAB_STEP;
		if (px >= 6 && t >= 0 && t < UI_NPAGES) g_page = t;
		return;
	}
	if (py < UI_ROW_Y0) return;
	const UiItem *vis[5];
	int nvis = ui_visible_items(g_page, vis);
	int idx = (py - UI_ROW_Y0) / UI_ROW_STEP;
	if (idx >= nvis) return;
	const UiItem *it = vis[idx];
	if (it->kind == UK_SLIDER) {
		if (px >= 140 && px < 230) ui_adjust(it->id, -1);
		else if (px >= 230)        ui_adjust(it->id, +1);
	} else if (it->kind == UK_TOGGLE || it->kind == UK_BUTTON) {
		ui_adjust(it->id, +1);
	}
}

/* the map vote: two buttons on the bottom screen while the players in the queue are voting */
static bool vote_on(void) { return !g_hideUI && g_online && g_zone == 1 && g_scene == SC_GAME && g_net.voting && g_net.queued && !g_paused && !g_shopOpen; }
static int  vote_hit(int px, int py)
{
	if (!vote_on() || py < 180 || py >= 210) return -1;
	if (px >= 6 && px < 158) return 0;
	if (px >= 162 && px < 314) return 1;
	return -1;
}
static void vote_cast(int v)
{
	g_net.myVote = v + 1;
	u8 m[2] = { 'M', (u8)(v + 1) };
	nt_send_event(m, 2);
}

/* the sandbox buttons (bottom screen): SPAWN a prop, change the KIND, CLEAR all props, MONSTER / RUNNER, RESPAWN */
static int g_sbxKind = 1;
static const char *k_propNames[4] = { "", "BOX", "BALL", "BARREL" };
static bool sbx_on(void) { return !g_hideUI && g_online && g_zone == 3 && g_scene == SC_GAME && !g_paused && !g_shopOpen; }
static int  sbx_hit(int px, int py)
{
	if (!sbx_on() || py < 190 || py >= 214 || px < 6) return -1;
	int i = (px - 6) / 62;
	return (i >= 0 && i < 5) ? i : -1;
}
static void sbx_press(int i)
{
	switch (i) {
	case 0: prop_spawn(g_sbxKind); break;
	case 1: g_sbxKind = g_sbxKind % 3 + 1; break;
	case 2: prop_clear_all(); break;
	case 3:
		for (int h = 0; h < 2; h++) release_hand(&g_act[0], h);
		grab_clear();
		g_act[0].monster = !g_act[0].monster;
		break;
	default: sandbox_respawn(); break;
	}
}

#define RIP_STRIP_Y 217
#define RIP_STRIP_H 22
static bool ripstrip_on(void) { return !g_hideUI && g_scene == SC_GAME && g_act[0].alive && g_act[0].monster; }
static int  ripstrip_hit(int px, int py)           /* which RIP button is at this touch (-1 = none) */
{
	if (!ripstrip_on() || py < RIP_STRIP_Y || py >= RIP_STRIP_Y + RIP_STRIP_H || px < 6) return -1;
	int i = (px - 6) / 62;
	return (i >= 0 && i < RS_N) ? i : -1;
}

static bool in_mic_button(int px, int py)          /* MIC / MUTE in the top bar (online only) */
{
	return g_online && px >= 160 && px < 212 && py < 26;
}

static bool in_menu_button(int px, int py)         /* MENU / CLOSE at the top right (upper half; touch schemes only) */
{
	return !g_hideUI && eff_scheme() != SCHEME_DUAL && px >= 222 && py < 17;
}

static bool in_hide_button(int px, int py)         /* HIDE UI / SHOW UI at the top right */
{
	if (px < 222) return false;
	if (g_hideUI) return py < 28;
	return eff_scheme() == SCHEME_DUAL ? py < 22 : (py >= 17 && py < 33);
}

static void ui_build(void)
{
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	char buf[64];
	const Actor *me = &g_act[0];
	const bool hang = g_online && (g_zone == 1 || g_zone == 3);

	if (g_hideUI) {                                           /* everything hidden: only the SHOW UI button (and MIC online) stay */
		if (g_online) {
			const Col dark = { 0.05f, 0.04f, 0.02f, 1.0f };
			vb_rect(b, 160, 4, 52, 18, g_vcMuted ? C_RED : C_GREEN);
			vb_text_c(b, 186, 5, 2, g_vcMuted ? "MUTE" : "MIC", dark, false);
		}
		vb_rect(b, 222, 4, 92, 24, C_PANEL2);
		vb_text_c(b, 268, 8, 2, "SHOW UI", C_CREAM, false);
		vb_flush(b, g_uiStart);
		return;
	}

	/* header */
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	if (hang) snprintf(buf, sizeof(buf), "%s", g_zone == 3 ? "SANDBOX" : "HANGOUT"); else snprintf(buf, sizeof(buf), "ROUND %d", g_round);
	vb_text(b, 8, 4, 2, buf, C_YELLOW);
	{
		const char *role = hang ? "ONLINE" : (!me->alive ? "OUT" : (g_phase == PH_WAIT ? "LOBBY" : (me->monster ? "MONSTER" : "RUNNER")));
		Col rc = hang ? C_CREAM : (!me->alive ? C_GREY : (g_phase == PH_WAIT ? C_CREAM : (me->monster ? C_RED : C_GREEN)));
		float w = (float)text_w(role, 1) + 10.0f;
		vb_rect(b, 104, 5, w, 14, rc);
		vb_text(b, 109, 9, 1, role, (Col){ 0.05f, 0.04f, 0.02f, 1.0f });
	}
	int secs = (int)ceilf(g_phaseT);
	if (secs < 0) secs = 0;
	if (hang) {
		if (g_net.queued) snprintf(buf, sizeof(buf), "IN QUEUE  %d QUEUED  %d HERE", g_net.nQueued, g_net.nPlayers);
		else              snprintf(buf, sizeof(buf), "%d PLAYERS HERE", g_net.nPlayers);
	} else if (g_phase == PH_WAIT)   snprintf(buf, sizeof(buf), "WAITING FOR PLAYERS  (%d HERE)", g_net.nPlayers);
	else if (g_phase == PH_INTERMISSION)  snprintf(buf, sizeof(buf), "INTERMISSION  MONSTER FREE IN %d", secs);
	else if (g_phase == PH_RUNNING)  snprintf(buf, sizeof(buf), "TIME %d:%02d   RUNNERS LEFT %d", secs / 60, secs % 60, count_runners());
	else                             snprintf(buf, sizeof(buf), "ROUND OVER  NEXT IN %d", secs);
	vb_text(b, 8, 23, 1, buf, C_CREAM);
	if (g_online) {                                           /* MIC button: green = on, red = muted */
		const Col dark = { 0.05f, 0.04f, 0.02f, 1.0f };
		vb_rect(b, 160, 4, 52, 18, g_vcMuted ? C_RED : C_GREEN);
		vb_text_c(b, 186, 5, 2, g_vcMuted ? "MUTE" : "MIC", dark, false);
	}
	if (eff_scheme() != SCHEME_DUAL) {
		vb_rect(b, 222, 2, 92, 15, g_menuOpen ? C_PANEL2 : C_YELLOW);
		vb_text_c(b, 268, 5, 1, g_menuOpen ? "CLOSE" : "MENU", g_menuOpen ? C_CREAM : (Col){ 0.05f, 0.04f, 0.02f, 1.0f }, false);
		vb_rect(b, 222, 18, 92, 15, C_PANEL2);
		vb_text_c(b, 268, 21, 1, "HIDE UI", C_CREAM, false);
	} else {
		vb_rect(b, 222, 3, 92, 18, C_PANEL2);
		vb_text_c(b, 268, 4, 2, "HIDE UI", C_CREAM, false);
		snprintf(buf, sizeof(buf), "W %d  L %d", g_wins, g_losses);
		vb_text(b, 314.0f - (float)text_w(buf, 1), 24, 1, buf, C_CREAM);
	}

	if (ui_visible()) {
		/* tabs */
		for (int i = 0; i < UI_NPAGES; i++) {
			float x = 6.0f + (float)(i * UI_TAB_STEP);
			bool sel = (i == g_page);
			vb_rect(b, x, UI_TAB_Y, 58, UI_TAB_H, sel ? C_YELLOW : C_PANEL);
			vb_text_c(b, x + 29.0f, UI_TAB_Y + 5, 2, k_pageNames[i], sel ? (Col){ 0.05f, 0.04f, 0.02f, 1.0f } : C_GREY, false);
		}
		/* rows */
		const UiItem *vis[5];
		int nvis = ui_visible_items(g_page, vis);
		for (int i = 0; i < nvis; i++) {
			const UiItem *it = vis[i];
			float y = (float)(UI_ROW_Y0 + i * UI_ROW_STEP);
			char val[32];
			ui_value(it->id, val, sizeof(val));
			vb_rect(b, 6, y, 308, 28, C_PANEL);
			vb_text(b, 14, y + 7, 2, it->label, C_CREAM);
			if (it->kind == UK_SLIDER) {
				vb_rect(b, 150, y + 2, 40, 24, C_PANEL2);
				vb_text_c(b, 170, y + 2, 3, "-", C_YELLOW, false);
				vb_rect(b, 270, y + 2, 40, 24, C_PANEL2);
				vb_text_c(b, 290, y + 2, 3, "+", C_YELLOW, false);
				vb_text_c(b, 230, y + 5, 2, val, C_WHITE, false);
				int *p = setting_slot(it->id);
				float frac = (float)*p / (float)k_setMax[it->id];
				vb_rect(b, 196, y + 23, 68, 3, (Col){ 0.10f, 0.09f, 0.05f, 1.0f });
				vb_rect(b, 196, y + 23, 68.0f * frac, 3, C_YELLOW);
			} else {
				vb_rect(b, 150, y + 2, 160, 24, C_PANEL2);
				if (it->kind == UK_TOGGLE) {
					vb_text_c(b, 226, y + 7, 2, val, C_WHITE, false);
					vb_text(b, 298, y + 7, 2, ">", C_YELLOW);
				} else {
					vb_text_c(b, 230, y + 7, 2, "TAP TO START", C_YELLOW, false);
				}
			}
		}
		if (g_page == 4) {                                   /* help page */
			static const char *k_helpNew[] = {
				"GYRO + D-PAD ........ LOOK",
				"L/ZL  R/ZR .......... HAND UP/DOWN",
				"L+ZL = LEFT GRAB   R+ZR = RIGHT GRAB",
				"PRESS ONCE TO GRAB, AGAIN TO LET GO",
				"START PAUSE MENU   X: JUMP   Y: ARM MODE",
				"SELECT RECENTER (HOLD 1.5S = GYRO SETUP)",
				"Y ON THE SHOP MAT OPENS THE SHOP",
				"MONSTER: GRAB A RUNNER AND HOLD.",
				"HOLD WITH BOTH HANDS (A + B), THEN PULL",
				"YOUR ARMS APART TO RIP THEM. HOLDING IS SAFE.",
				"SWING YOUR ARMS, LET GO = THROW THEM!"
			};
			static const char *k_helpOld[] = {
				"OLD 3DS MODE (AUTO-RESET ALWAYS ON)",
				"GYRO + D-PAD ........ LOOK",
				"L  R ................ THAT HAND DOWN",
				"PRESS L / R NEAR SOMETHING = GRAB IT",
				"PRESS ONCE TO GRAB, AGAIN TO LET GO",
				"START PAUSE MENU   X: JUMP   MENU: SETTINGS",
				"SELECT RECENTER (HOLD 1.5S = GYRO SETUP)",
				"MONSTER: GRAB A RUNNER AND HOLD.",
				"HOLD WITH BOTH HANDS (A + B), THEN PULL",
				"YOUR ARMS APART TO RIP THEM. HOLDING IS SAFE.",
				"SWING YOUR ARMS, LET GO = THROW THEM!"
			};
			static const char *k_helpWalk[] = {
				"WALKING: SAME SPEED IN EVERY STYLE",
				"MOVE: STICK OR D-PAD (SEE THE MOVE TAB)",
				"LOOK: GYRO + C-STICK (D-PAD TOO IN STICK WALK)",
				"A: RIGHT HAND GRAB   B: LEFT HAND GRAB",
				"PRESS ONCE TO GRAB, AGAIN TO LET GO",
				"L / ZL ............. PULL ARMS APART",
				"START PAUSE MENU   SELECT RECENTER",
				"MONSTER: GRAB A RUNNER WITH A + B.",
				"WHILE HOLDING, ALSO HOLD L TO RIP THEM.",
				"TURN FAST, THEN LET GO = THROW THEM!",
				"X = JUMP. NO WALL HANGING, NO FLYING"
			};
			const char **k_help = walk_style() ? k_helpWalk : (g_o3ds ? k_helpOld : k_helpNew);
			for (int i = 0; i < 11; i++) {
				const char *line = k_help[i];
				vb_text(b, 12, 72.0f + (float)i * 14.0f, 1, line, i >= 7 ? C_YELLOW : C_CREAM);
			}
		}
	} else {
		/* touch pad */
		vb_rect(b, 6, 40, 308, 180, C_PANEL);
		vb_rect(b, 6, 40, 308, 2, C_PANEL2); vb_rect(b, 6, 218, 308, 2, C_PANEL2);
		vb_rect(b, 6, 40, 2, 180, C_PANEL2); vb_rect(b, 312, 40, 2, 180, C_PANEL2);
		if (eff_scheme() == SCHEME_ALTTOUCH) {
			vb_rect(b, 159, 42, 2, 176, C_PANEL2);
			vb_text_c(b, 83, 112, 2, "LEFT HAND", C_CREAM, false);
			vb_text_c(b, 237, 112, 2, "RIGHT HAND", C_CREAM, false);
			vb_text_c(b, 83, 134, 1, "SLAP / SWIPE HERE", C_GREY, false);
			vb_text_c(b, 237, 134, 1, "SLAP / SWIPE HERE", C_GREY, false);
		} else {
			snprintf(buf, sizeof(buf), "TOUCH = %s HAND", g_set.stickSwap ? "LEFT" : "RIGHT");
			vb_text_c(b, 160, 108, 2, buf, C_CREAM, false);
			snprintf(buf, sizeof(buf), "CIRCLE PAD = %s HAND", g_set.stickSwap ? "RIGHT" : "LEFT");
			vb_text_c(b, 160, 134, 1, buf, C_GREY, false);
		}
		if (g_touchOwner == 1) vb_rect(b, (float)clampi(g_touchX, 8, 306) - 5, (float)clampi(g_touchY, 42, 214) - 5, 10, 10, C_YELLOW);
	}

	if (vote_on()) {
		const Col dk = { 0.05f, 0.04f, 0.02f, 1.0f };
		vb_text(b, 6, 168, 1, "VOTE FOR THE MAP", C_YELLOW);
		for (int i = 0; i < 2; i++) {
			float x = 6.0f + 156.0f * (float)i;
			bool sel = (g_net.myVote == i + 1);
			vb_rect(b, x, 180, 152, 30, sel ? C_YELLOW : C_PANEL2);
			snprintf(buf, sizeof(buf), "%s %d", k_mapNames[i], g_net.votes[i]);
			vb_text_c(b, x + 76.0f, 191, 1, buf, sel ? dk : C_CREAM, false);
		}
	}

	if (sbx_on()) {
		const char *lab[5] = { "SPAWN", k_propNames[g_sbxKind], "CLEAR", g_act[0].monster ? "RUNNER" : "MONSTER", "RESPAWN" };
		for (int i = 0; i < 5; i++) {
			float x = 6.0f + 62.0f * (float)i;
			vb_rect(b, x, 190, 60, 24, C_PANEL2);
			vb_text_c(b, x + 30.0f, 198, 1, lab[i], i == 1 ? C_YELLOW : C_CREAM, false);
		}
	}

	/* footer */
	if (ripstrip_on()) {                                      /* the monster picks what to rip off */
		static const char *k_rs[RS_N] = { "L ARM", "R ARM", "BOTH ARMS", "HEAD", "IN HALF" };
		for (int i = 0; i < RS_N; i++) {
			float x = 6.0f + (float)(i * 62);
			bool sel = (i == g_ripSel);
			vb_rect(b, x, RIP_STRIP_Y, 60, RIP_STRIP_H, sel ? C_YELLOW : C_PANEL2);
			vb_text_c(b, x + 30.0f, RIP_STRIP_Y + 7, 1, k_rs[i], sel ? (Col){ 0.05f, 0.04f, 0.02f, 1.0f } : C_CREAM, false);
		}
		vb_flush(b, g_uiStart);
		return;
	}
	vb_text(b, 6, 224, 1, walk_style() ? "A/B: GRAB  X: JUMP  SELECT: RECENTER" : (g_o3ds ? "OLD 3DS  L/R: HAND DOWN + GRAB  X: JUMP" : "L+ZL / R+ZR = GRAB  X: JUMP  Y: ARM MODE"), C_GREY);
	vb_text(b, 6, 232, 1, g_calMsg[0] ? g_calMsg : g_saveStatus, g_calMsg[0] ? C_YELLOW : C_GREY);
	vb_flush(b, g_uiStart);
}

/* ---------------------------------------------------------------------------
 *  Start menu (ONLINE / OFFLINE) and the "connecting" screen
 * ------------------------------------------------------------------------- */
static int   g_menuSel = 0;                  /* 0 = ONLINE, 1 = OFFLINE */
static float g_menuT = 0.0f;
static char  g_serverHost[96] = DEFAULT_SERVER_HOST;

/* "https://Name.workers.dev/ws" -> "name.workers.dev" */
static void server_clean(char *s)
{
	for (char *q = s; *q; q++) *q = (char)tolower((unsigned char)*q);
	char *p = s;
	while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
	static const char *k_pre[4] = { "https://", "http://", "wss://", "ws://" };
	for (int i = 0; i < 4; i++) {
		size_t l = strlen(k_pre[i]);
		if (strncmp(p, k_pre[i], l) == 0) { p += l; break; }
	}
	size_t n = 0;
	while (p[n] && p[n] != '/' && p[n] != ' ' && p[n] != '\t' && p[n] != '\r' && p[n] != '\n' && n < 90) n++;
	memmove(s, p, n);
	s[n] = 0;
}

static void server_load(void)
{
	FILE *f = fopen(SERVER_PATH, "rb");
	if (!f) { server_clean(g_serverHost); return; }
	char buf[128];
	size_t n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = 0;
	server_clean(buf);
	if (buf[0]) snprintf(g_serverHost, sizeof(g_serverHost), "%.90s", buf);
}

static void server_save(void)
{
	FILE *f = fopen(SERVER_PATH, "wb");
	if (!f) return;
	fputs(g_serverHost, f);
	fclose(f);
}

/* the 3DS on-screen keyboard */
static void server_edit(void)
{
	static SwkbdState kb;
	char buf[96];
	snprintf(buf, sizeof(buf), "%s", g_serverHost);
	swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, 90);
	swkbdSetHintText(&kb, "yourname.workers.dev");
	swkbdSetInitialText(&kb, buf);
	swkbdSetValidation(&kb, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
	SwkbdButton b = swkbdInputText(&kb, buf, sizeof(buf));
	if (b != SWKBD_BUTTON_NONE && b != SWKBD_BUTTON_LEFT) {
		server_clean(buf);
		if (buf[0]) { snprintf(g_serverHost, sizeof(g_serverHost), "%.90s", buf); server_save(); }
	}
}

#ifndef NAME_PATH
#define NAME_PATH "sdmc:/gt3ds_name.txt"
#endif

static void name_load(void)
{
	FILE *f = fopen(NAME_PATH, "rb");
	if (!f) return;
	char buf[40];
	size_t n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = 0;
	name_clean(g_playerName, sizeof(g_playerName), buf, (int)n);
}

static void name_save(void)
{
	FILE *f = fopen(NAME_PATH, "wb");
	if (!f) return;
	fputs(g_playerName, f);
	fclose(f);
}

/* the 3DS on-screen keyboard: type the name that floats above your head */
static void name_edit(void)
{
	static SwkbdState kb;
	char buf[40];
	snprintf(buf, sizeof(buf), "%s", g_playerName);
	swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, 12);
	swkbdSetHintText(&kb, "your name");
	swkbdSetInitialText(&kb, buf);
	swkbdSetValidation(&kb, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
	SwkbdButton b = swkbdInputText(&kb, buf, sizeof(buf));
	if (b != SWKBD_BUTTON_NONE && b != SWKBD_BUTTON_LEFT) {
		name_clean(g_playerName, sizeof(g_playerName), buf, (int)strlen(buf));
		name_save();
		g_net.nameT = 0.0f;
		g_net.nameDone = false;                               /* ask the server for this name right away */
	}
}

/* type a private room code (letters and numbers, up to 6).  Empty = public rooms.  true = it changed */
static bool code_edit(void)
{
	static SwkbdState kb;
	char buf[24], clean[8];
	int n = 0;
	snprintf(buf, sizeof(buf), "%s", g_roomCode);
	swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, 6);
	swkbdSetHintText(&kb, "room code (empty = public)");
	swkbdSetInitialText(&kb, buf);
	swkbdSetValidation(&kb, SWKBD_ANYTHING, 0, 0);
	SwkbdButton b = swkbdInputText(&kb, buf, sizeof(buf));
	if (b == SWKBD_BUTTON_NONE || b == SWKBD_BUTTON_LEFT) return false;
	for (int i = 0; buf[i] && n < 6; i++)
		if (isalnum((unsigned char)buf[i])) clean[n++] = (char)toupper((unsigned char)buf[i]);
	clean[n] = 0;
	if (strcmp(clean, g_roomCode) == 0) return false;
	snprintf(g_roomCode, sizeof(g_roomCode), "%s", clean);
	return true;
}

static bool hit(int px, int py, int x, int y, int w, int h) { return px >= x && px < x + w && py >= y && py < y + h; }

static void menu_begin_online(void)
{
	g_menuNote[0] = 0;
	g_zone = 0;
	if (!g_serverHost[0]) {
		server_edit();
		if (!g_serverHost[0]) { snprintf(g_menuNote, sizeof(g_menuNote), "TYPE YOUR SERVER NAME FIRST"); return; }
	}
	net_reset();
	g_online = false;
	g_round = 0; g_wins = g_losses = 0;
	char why[80];
	if (!nt_start(g_serverHost, why, sizeof(why))) { snprintf(g_menuNote, sizeof(g_menuNote), "%s", why); return; }
	g_scene = SC_CONNECT;
}

static void return_to_menu(const char *note)
{
	nt_stop();
	g_online = false;
	memset(g_act, 0, sizeof(g_act));
	memset(g_nr, 0, sizeof(g_nr));
	memset(g_gib, 0, sizeof(g_gib)); gore_clear();
	memset(g_half, 0, sizeof(g_half));
	g_hurt = g_slap = g_shake = 0.0f;
	g_monster = 0;
	g_zone = 0;
	g_phase = PH_INTERMISSION;
	g_msgTimer = 0;
	g_scene = SC_MENU;
	g_paused = false; g_infoOpen = false; g_passOpen = false; g_friendsOpen = false; g_menuOpen = false; g_hideUI = false; g_touchOwner = 0; g_shopOpen = false; grab_clear();
	snprintf(g_menuNote, sizeof(g_menuNote), "%s", note ? note : "");
}

/* while playing online: if the connection dies, go back to the menu with the reason */
static void online_watch(void)
{
	if (g_online) nt_watchdog();
	if (!g_online || g_nt.state != NETS_ERROR) return;
	char st[80];
	nt_get_status(st, sizeof(st));
	return_to_menu(st);
}

static void menu_frame(u32 down)
{
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	int px = tp.px, py = tp.py;
	g_menuT += DT;

	if (g_scene == SC_MENU) {
		bool goOnline = false, goOffline = false;
		if (down & KEY_DUP) g_menuSel = 0;
		if (down & KEY_DDOWN) g_menuSel = 1;
		if (down & KEY_A) { if (g_menuSel == 0) goOnline = true; else goOffline = true; }
		if (down & KEY_Y) server_edit();
		if (down & KEY_B) name_edit();
		if (down & KEY_X) g_infoOpen = true;
		if (down & KEY_SELECT) up_open(g_serverHost);
		if (down & (KEY_L | KEY_R)) code_edit();
		if (tap) {
			if (hit(px, py, 20, 42, 280, 44)) goOnline = true;
			else if (hit(px, py, 20, 92, 280, 44)) goOffline = true;
			else if (hit(px, py, 20, 144, 135, 26)) server_edit();
			else if (hit(px, py, 165, 144, 135, 26)) g_infoOpen = true;
			else if (hit(px, py, 20, 176, 135, 26)) name_edit();
			else if (hit(px, py, 165, 176, 135, 26)) up_open(g_serverHost);
			else if (hit(px, py, 20, 205, 280, 20)) code_edit();
		}
		if (goOffline) {
			g_online = false;
			g_zone = 0;
			g_menuNote[0] = 0;
			g_round = 0; g_wins = g_losses = 0;
			start_round();
			g_scene = SC_GAME;
		} else if (goOnline) {
			menu_begin_online();
		}
	} else if (g_scene == SC_CONNECT) {
		net_pump();                                       /* may switch to SC_GAME once the first snapshot arrives */
		if (g_scene != SC_CONNECT) return;
		nt_watchdog();                                    /* gives up after 25 s instead of waiting for ever */
		char st[80];
		int s = nt_get_status(st, sizeof(st));
		bool err = (s == NETS_ERROR) || g_net.full;
		if (!err) {
			if ((down & KEY_B) || (tap && hit(px, py, 60, 150, 200, 44))) { nt_stop(); g_online = false; g_scene = SC_MENU; }
		} else {
			if (down & KEY_B) { nt_stop(); g_online = false; g_scene = SC_MENU; }
			else if (tap && hit(px, py, 20, 150, 135, 44)) { nt_stop(); g_scene = SC_MENU; menu_begin_online(); }
			else if (tap && hit(px, py, 165, 150, 135, 44)) { nt_stop(); g_online = false; g_scene = SC_MENU; }
			else if ((tap && hit(px, py, 20, 202, 135, 26)) || (down & KEY_Y)) { nt_stop(); g_online = false; g_scene = SC_MENU; server_edit(); }
			else if ((tap && hit(px, py, 165, 202, 135, 26)) || (down & KEY_X)) g_infoOpen = true;
		}
	}
}

static void menu_btn(VBuf *b, float x, float y, float w, float h, const char *label, int scale, bool hot)
{
	vb_rect(b, x - 2, y - 2, w + 4, h + 4, hot ? C_YELLOW : C_PANEL2);
	vb_rect(b, x, y, w, h, hot ? C_PANEL2 : C_PANEL);
	vb_text_c(b, x + w * 0.5f, y + (h - 8.0f * (float)scale) * 0.5f, scale, label, hot ? C_YELLOW : C_CREAM, false);
}

static void menu_hud_build(void)
{
	VBuf *b = &g_hudB;
	vb_init(b, g_hudStart, HUD_VERTS);
	vb_rect(b, 0, 0, 400, 240, (Col){ 0.0f, 0.0f, 0.0f, 0.45f });
	vb_text_c(b, 200, 24, 4, "BACKROOMS", C_YELLOW, true);
	vb_text_c(b, 200, 62, 3, "MONSTER TAG", C_CREAM, true);
	{
		char vtxt[24];
		snprintf(vtxt, sizeof(vtxt), "VERSION %d", GAME_VERSION);
		vb_text_sh(b, 392.0f - (float)text_w(vtxt, 1), 8, 1, vtxt, C_GREY);
	}
	if (g_scene == SC_MENU) {
		vb_text_c(b, 200, 118, 2, "PICK A MODE ON THE TOUCH SCREEN", C_WHITE, true);
		vb_text_c(b, 200, 148, 1, "ONLINE: PLAY WITH OTHER PEOPLE (NO BOTS)", C_GREEN, true);
		vb_text_c(b, 200, 162, 1, "OFFLINE: PLAY ALONE AGAINST 5 BOTS", C_GREEN, true);
		vb_text_c(b, 200, 190, 1, "D-PAD UP/DOWN + A ALSO WORKS", C_GREY, true);
		if (g_menuNote[0]) vb_text_c(b, 200, 210, 1, g_menuNote, C_YELLOW, true);
	} else {
		char st[80];
		int s = nt_get_status(st, sizeof(st));
		bool err = (s == NETS_ERROR) || g_net.full;
		vb_text_c(b, 200, 118, 3, err ? "COULD NOT JOIN" : "CONNECTING...", err ? C_RED : C_YELLOW, true);
		const char *msg = g_net.full ? "THE SERVER IS FULL (6 PLAYERS MAX)" : st;
		vb_text_c(b, 200, 158, text_w(msg, 2) <= 380 ? 2 : 1, msg, C_CREAM, true);
		if (err && g_ntDiag[0][0]) {
			for (int i = 0; i < 5; i++)
				if (g_ntDiag[i][0]) vb_text_c(b, 200, 176.0f + 10.0f * (float)i, 1, g_ntDiag[i], C_YELLOW, true);
			vb_text_c(b, 200, 229, 1, g_serverHost, C_GREY, true);
		} else {
			vb_text_c(b, 200, 190, 1, g_serverHost, C_GREY, true);
		}
	}
	vb_flush(b, g_hudStart);
}

static void menu_ui_build(void)
{
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, g_scene == SC_MENU ? "PLAY" : "ONLINE", C_YELLOW);
	char buf[128];
	if (g_scene == SC_MENU) {
		menu_btn(b, 20, 42, 280, 44, "ONLINE", 3, g_menuSel == 0);
		menu_btn(b, 20, 92, 280, 44, "OFFLINE", 3, g_menuSel == 1);
		menu_btn(b, 20, 144, 135, 26, "SET SERVER NAME", 1, false);
		menu_btn(b, 165, 144, 135, 26, "NET INFO", 1, false);
		snprintf(buf, sizeof(buf), "NAME: %s", g_playerName[0] ? g_playerName : "(TAP TO SET)");
		menu_btn(b, 20, 176, 135, 26, buf, 1, false);
		menu_btn(b, 165, 176, 135, 26, "UPDATE GAME", 1, false);
		snprintf(buf, sizeof(buf), "PRIVATE CODE: %s  (L/R)", g_roomCode[0] ? g_roomCode : "NONE");
		menu_btn(b, 20, 205, 280, 20, buf, 1, g_roomCode[0] != 0);
		if (g_menuNote[0]) vb_text(b, 8, 230, 1, g_menuNote, C_YELLOW);
		else vb_text(b, 8, 230, 1, "Y:SERVER B:NAME X:INFO SELECT:UPDATE START:EXIT", C_GREY);
	} else {
		char st[80];
		int s = nt_get_status(st, sizeof(st));
		bool err = (s == NETS_ERROR) || g_net.full;
		if (!err) {
			int dots = (int)(g_menuT * 3.0f) % 4;
			snprintf(buf, sizeof(buf), "PLEASE WAIT%.*s", dots, "...");
			vb_text_c(b, 160, 70, 2, buf, C_CREAM, false);
			vb_text_c(b, 160, 100, 1, st, C_GREY, false);
			menu_btn(b, 60, 150, 200, 44, "CANCEL", 2, false);
			vb_text(b, 8, 232, 1, "B: CANCEL", C_GREY);
		} else {
			menu_btn(b, 20, 150, 135, 44, "TRY AGAIN", 2, true);
			menu_btn(b, 165, 150, 135, 44, "BACK", 2, false);
			menu_btn(b, 20, 202, 135, 26, "CHANGE SERVER NAME", 1, false);
			menu_btn(b, 165, 202, 135, 26, "NET INFO", 1, false);
			vb_text_c(b, 160, 70, 2, "NO CONNECTION", C_RED, false);
			vb_text_c(b, 160, 100, 1, "SEE THE MESSAGE ON THE TOP SCREEN", C_GREY, false);
		}
	}
	vb_flush(b, g_uiStart);
}

/* ---------------------------------------------------------------------------
 *  NETWORK INFO screen (what each way of connecting did) and the PAUSE menu
 * ------------------------------------------------------------------------- */
static void info_frame(u32 down)
{
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	if ((down & (KEY_B | KEY_A)) || (tap && hit(tp.px, tp.py, 60, 190, 200, 40))) g_infoOpen = false;
}

static void info_hud_build(void)             /* top screen: the facts */
{
	VBuf *b = &g_hudB;
	vb_init(b, g_hudStart, HUD_VERTS);
	char buf[96], st[80], why[80];
	int s = nt_get_status(st, sizeof(st));
	const char *sn = (s == NETS_ONLINE) ? "ONLINE" : (s == NETS_CONNECTING ? "CONNECTING" : (s == NETS_ERROR ? "ERROR" : "OFF"));
	const char *tlsVer = "NO";
	const char *sysSsl = "NO";
#ifdef HAVE_MBEDTLS
	tlsVer = MBEDTLS_VERSION_STRING;
#endif
#ifdef HAVE_SSLC
	sysSsl = "YES";
#endif
	const char *sv1 = !g_nt.lockInit ? "-" : (g_nt.socUp ? "ON" : "OFF");
	const char *sv2 = !g_nt.lockInit ? "-" : (g_nt.sslUp ? "ON" : "OFF");
	const char *sv3 = !g_nt.lockInit ? "-" : (g_nt.psUp ? "ON" : "OFF");

	vb_rect(b, 0, 0, 400, 240, (Col){ 0.0f, 0.0f, 0.0f, 0.84f });
	vb_text_c(b, 200, 6, 2, "NETWORK INFO", C_YELLOW, false);
	snprintf(buf, sizeof(buf), "SERVER: %.52s", g_serverHost[0] ? g_serverHost : "(NOT SET)");
	vb_text(b, 8, 28, 1, buf, C_CREAM);
	snprintf(buf, sizeof(buf), "STATE: %s  %.42s", sn, st);
	vb_text(b, 8, 40, 1, buf, s == NETS_ONLINE ? C_GREEN : (s == NETS_ERROR ? C_RED : C_CREAM));
	snprintf(buf, sizeof(buf), "SERVICES: NETWORK %s  SYSTEM SSL %s  RANDOM %s", sv1, sv2, sv3);
	vb_text(b, 8, 52, 1, buf, C_GREY);
	snprintf(buf, sizeof(buf), "THIS BUILD: TLS LIBRARY %s  SYSTEM SSL %s", tlsVer, sysSsl);
	vb_text(b, 8, 64, 1, buf, C_GREY);
	vb_text(b, 8, 78, 1, "WAYS TO CONNECT  (RESULT OF THE LAST TRY OF EACH)", C_YELLOW);
	for (int m = 0; m < NM_COUNT; m++) {
		int ls;
		nt_log_get(m, &ls, why, sizeof(why));
		float y = 92.0f + 21.0f * (float)m;
		snprintf(buf, sizeof(buf), "%d  %s", m + 1, k_nmName[m]);
		vb_text(b, 8, y, 1, buf, C_WHITE);
		vb_text(b, 100, y, 1, ls == NL_OK ? "WORKED" : (ls == NL_FAILED ? "FAILED" : "NOT TRIED"),
				ls == NL_OK ? C_GREEN : (ls == NL_FAILED ? C_RED : C_GREY));
		if (ls != NL_UNTRIED) {
			snprintf(buf, sizeof(buf), "%.62s", why);
			vb_text(b, 16, y + 9.0f, 1, buf, ls == NL_OK ? C_CREAM : C_YELLOW);
		}
	}
	snprintf(buf, sizeof(buf), "LAST WAY THAT WORKED: %s", g_ntBest >= 0 ? k_nmName[g_ntBest] : "NONE YET");
	vb_text(b, 8, 200, 1, buf, C_CREAM);
	if (g_online) snprintf(buf, sizeof(buf), "IN AN ONLINE GAME: %d PLAYERS  PING %d MS", g_net.nPlayers, g_net.ping);
	else          snprintf(buf, sizeof(buf), "NOT IN AN ONLINE GAME");
	vb_text(b, 8, 212, 1, buf, C_GREY);
	vb_text_c(b, 200, 229, 1, "B OR A = BACK", C_GREY, false);
	vb_flush(b, g_hudStart);
}

static void info_ui_build(void)              /* bottom screen: how to read the codes + BACK */
{
	static const char *k_legend[] = {
		"HOW TO READ THE CODES",
		"S = BYTES THE 3DS SENT, R = BYTES IT GOT",
		"ST = STEP WHERE THE SECURE HANDSHAKE STOPPED",
		"-0X0050 = THE OTHER SIDE HUNG UP",
		"-0X004C / -0X004E = READING / SENDING FAILED",
		"-0X7780 = THE SERVER SENT A FATAL ALERT",
		"SYSTEM WAY: R = BYTES THE READ CLAIMS,",
		"N = BYTES REALLY WRITTEN (0 = FAKE: EMULATOR?)",
		"SERVER SAID 404 = NOT THE GAME SERVER"
	};
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "NET INFO", C_YELLOW);
	for (int i = 0; i < 9; i++) vb_text(b, 8, 46.0f + 13.0f * (float)i, 1, k_legend[i], i == 0 ? C_YELLOW : C_CREAM);
	menu_btn(b, 60, 190, 200, 40, "BACK", 2, true);
	vb_flush(b, g_uiStart);
}

/* ---------------------------------------------------------------------------
 *  UPDATER screens (top: the facts, bottom: the buttons)
 * ------------------------------------------------------------------------- */
static void up_frame(u32 down)
{
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	int st = g_up.state;
	bool act = (down & KEY_A) || (tap && hit(tp.px, tp.py, 20, 60, 280, 50));
	bool back = (down & KEY_B) || (tap && hit(tp.px, tp.py, 20, 130, 280, 40));
	if (back) { g_upOpen = false; return; }
	if (!act) return;
	if (st == UP_DONE) g_quit = true;
	else if (st == UP_IDLE || st == UP_ERROR) up_begin(g_serverHost);
}

static void up_hud_build(void)
{
	VBuf *b = &g_hudB;
	vb_init(b, g_hudStart, HUD_VERTS);
	char buf[96], msg[80];
	up_get_msg(msg, sizeof(msg));
	int st = g_up.state;
	if (st == UP_IDLE) snprintf(msg, sizeof(msg), "PRESS A TO DOWNLOAD AND INSTALL");
	vb_rect(b, 0, 0, 400, 240, (Col){ 0.0f, 0.0f, 0.0f, 0.84f });
	vb_text_c(b, 200, 30, 4, "UPDATER", C_YELLOW, true);
	if (g_net.latest > 0) snprintf(buf, sizeof(buf), "YOUR VERSION %d   NEWEST VERSION %d", GAME_VERSION, g_net.latest);
	else snprintf(buf, sizeof(buf), "YOUR VERSION %d", GAME_VERSION);
	vb_text_c(b, 200, 74, 1, buf, (g_net.latest > GAME_VERSION) ? C_YELLOW : C_GREY, true);
	Col mc = (st == UP_ERROR) ? C_RED : ((st == UP_DONE) ? C_GREEN : C_WHITE);
	vb_text_c(b, 200, 110, text_w(msg, 2) <= 380 ? 2 : 1, msg, mc, true);
	if (st == UP_DOWNLOADING) {
		float frac = g_up.total > 0 ? (float)g_up.got / (float)g_up.total : 0.0f;
		vb_bar(b, 60, 150, 280, 12, frac, C_GREEN);
		if (g_up.total > 0) snprintf(buf, sizeof(buf), "%d / %d KB", g_up.got / 1024, g_up.total / 1024);
		else snprintf(buf, sizeof(buf), "%d KB", g_up.got / 1024);
		vb_text_c(b, 200, 170, 1, buf, C_GREY, true);
	}
	if (st == UP_DONE) vb_text_c(b, 200, 150, 1, "PRESS A TO QUIT, THEN OPEN THE GAME FROM THE HOME MENU", C_CREAM, true);
	vb_text_c(b, 200, 226, 1, g_serverHost[0] ? g_serverHost : "(NO SERVER NAME SET)", C_GREY, true);
	vb_flush(b, g_hudStart);
}

static void up_ui_build(void)
{
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	int st = g_up.state;
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "UPDATE", C_YELLOW);
	const char *lab = (st == UP_DONE) ? "QUIT GAME" : (st == UP_DOWNLOADING ? "PLEASE WAIT..." : (st == UP_ERROR ? "TRY AGAIN" : "DOWNLOAD + INSTALL"));
	menu_btn(b, 20, 60, 280, 50, lab, 2, st == UP_IDLE || st == UP_DONE);
	menu_btn(b, 20, 130, 280, 40, "BACK", 2, false);
	vb_text(b, 8, 186, 1, "DOWNLOADS THE NEWEST .CIA FROM YOUR GITHUB RELEASE", C_GREY);
	vb_text(b, 8, 198, 1, "AND INSTALLS IT. THEN OPEN IT FROM THE HOME MENU.", C_GREY);
	vb_text(b, 8, 232, 1, "A: BUTTON   B: BACK", C_GREY);
	vb_flush(b, g_uiStart);
}

static void pass_frame(u32 down);
enum { PA_RESUME, PA_MIC, PA_INFO, PA_MENU, PA_QUIT, PA_RESPAWN, PA_NAME, PA_PASS, PA_UPDATE, PA_CODE, PA_FRIENDS };
#define PAUSE_Y0    42
#define PAUSE_STEP  19
#define PAUSE_H     17

/* ---- FRIENDS screen (pause menu): everybody in your room, with a button to add / accept / remove ---- */
static int g_friendSel = 0, g_friendRemove = -1;

static int friend_rows(int *slots)
{
	int n = 0;
	for (int e = 1; e < NUM_ACTORS; e++) if (g_nr[e].used) slots[n++] = e;
	return n;
}

static void friends_frame(u32 down)
{
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	if ((down & KEY_B) || (tap && hit(tp.px, tp.py, 222, 4, 92, 26))) { g_friendsOpen = false; return; }
	int slots[NUM_ACTORS], n = friend_rows(slots), pick = -1;
	if (!n) return;
	if (g_friendSel >= n) g_friendSel = 0;
	if (down & KEY_DUP)   { g_friendSel = (g_friendSel + n - 1) % n; g_friendRemove = -1; }
	if (down & KEY_DDOWN) { g_friendSel = (g_friendSel + 1) % n; g_friendRemove = -1; }
	if (down & KEY_A) pick = g_friendSel;
	if (tap) for (int i = 0; i < n; i++) if (hit(tp.px, tp.py, 6, 42 + 34 * i, 308, 30)) { pick = i; g_friendSel = i; }
	if (pick < 0) return;
	const int id = g_nr[slots[pick]].id & 7, rel = g_net.rel[id];
	if (rel == 4) return;
	int add = 1;
	if (rel == 3) {                                       /* removing a friend needs a second press */
		if (g_friendRemove != id) { g_friendRemove = id; return; }
		add = 0;
	} else if (rel == 1) add = 0;                         /* press again = take the request back */
	g_friendRemove = -1;
	u8 m[3] = { 'A', (u8)id, (u8)add };
	nt_send_event(m, 3);
}

static void friends_ui_build(VBuf *b)
{
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "FRIENDS", C_YELLOW);
	menu_btn(b, 222, 6, 92, 22, "BACK", 2, false);
	int slots[NUM_ACTORS], n = friend_rows(slots);
	if (!n) vb_text_c(b, 160, 100, 1, "NOBODY ELSE IS IN YOUR ROOM RIGHT NOW", C_GREY, false);
	for (int i = 0; i < n; i++) {
		const NetRemote *r = &g_nr[slots[i]];
		const int id = r->id & 7, rel = g_net.rel[id];
		const float y = 42.0f + 34.0f * (float)i;
		char nm[24];
		if (r->name[0]) snprintf(nm, sizeof(nm), "%s", r->name);
		else snprintf(nm, sizeof(nm), "PLAYER %d", r->id + 1);
		const char *what = rel == 3 ? (g_friendRemove == id ? "AGAIN = REMOVE" : "FRIENDS") : rel == 2 ? "ACCEPT" : rel == 1 ? "REQUEST SENT" : rel == 4 ? "OLD GAME" : "ADD FRIEND";
		if (i == g_friendSel) vb_rect(b, 4, y - 2, 312, 34, C_YELLOW);
		vb_rect(b, 6, y, 308, 30, C_PANEL);
		vb_text(b, 12, y + 7, 2, nm, rel == 3 ? C_GREEN : C_CREAM);
		vb_text(b, 308.0f - (float)text_w(what, 1), y + 11, 1, what, rel == 2 ? C_GREEN : C_GREY);
	}
	vb_text(b, 8, 232, 1, "D-PAD + A OR TAP    B: BACK", C_GREY);
}

static int pause_items(int *ids)             /* which rows the pause menu has (NET INFO only makes sense online) */
{
	int n = 0;
	ids[n++] = PA_RESUME;
	ids[n++] = PA_PASS;
	if (!g_online) ids[n++] = PA_RESPAWN;
	if (g_online) ids[n++] = PA_MIC;
	if (g_online) ids[n++] = PA_INFO;
	if (g_online) ids[n++] = PA_NAME;
	if (g_online) ids[n++] = PA_CODE;
	if (g_online) ids[n++] = PA_FRIENDS;
	ids[n++] = PA_UPDATE;
	ids[n++] = PA_MENU;
	ids[n++] = PA_QUIT;
	return n;
}

static void pause_frame(u32 down)
{
	if (g_passOpen) { pass_frame(down); return; }
	if (g_friendsOpen) { friends_frame(down); return; }
	if (g_infoOpen) { info_frame(down); return; }
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	int ids[12];
	int n = pause_items(ids);
	int pick = -1;
	if (g_pauseSel >= n) g_pauseSel = 0;
	if (down & KEY_DUP)   g_pauseSel = (g_pauseSel + n - 1) % n;
	if (down & KEY_DDOWN) g_pauseSel = (g_pauseSel + 1) % n;
	if (down & KEY_A) pick = g_pauseSel;
	if (down & KEY_B) pick = 0;                                  /* B = resume */
	if (tap)
		for (int i = 0; i < n; i++)
			if (hit(tp.px, tp.py, 20, PAUSE_Y0 + i * PAUSE_STEP, 280, PAUSE_H)) { pick = i; g_pauseSel = i; }
	if (pick < 0) return;
	switch (ids[pick]) {
	case PA_RESUME: g_paused = false; g_touchOwner = 0; break;
	case PA_RESPAWN: g_paused = false; g_touchOwner = 0; reset_player(); break;
	case PA_PASS:   g_passOpen = true; g_passSel = pass_level() < PASS_TIERS ? pass_level() : PASS_TIERS - 1; g_passMsgT = 0; break;
	case PA_MIC:    voice_toggle_mute(); break;
	case PA_INFO:   g_infoOpen = true; break;
	case PA_NAME:   name_edit(); break;
	case PA_UPDATE: up_open(g_serverHost); break;
	case PA_FRIENDS: g_friendsOpen = true; g_friendSel = 0; g_friendRemove = -1; break;
	case PA_CODE:
		if (code_edit()) { return_to_menu(NULL); menu_begin_online(); }     /* reconnect into that room */
		break;
	case PA_MENU:   return_to_menu(g_online ? "YOU LEFT THE ONLINE GAME" : NULL); break;
	default:        g_quit = true; break;
	}
}

static void pause_ui_build(void)
{
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	if (g_friendsOpen) { friends_ui_build(b); vb_flush(b, g_uiStart); return; }
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "PAUSED", C_YELLOW);
	vb_text(b, 120, 14, 1, g_online ? "ONLINE: THE GAME KEEPS RUNNING" : "OFFLINE: THE GAME IS STOPPED", C_CREAM);
	int ids[12];
	int n = pause_items(ids);
	for (int i = 0; i < n; i++) {
		const char *lab = (ids[i] == PA_FRIENDS) ? "FRIENDS" : (ids[i] == PA_CODE) ? "PRIVATE CODE" : (ids[i] == PA_UPDATE) ? (g_net.latest > GAME_VERSION ? "UPDATE GAME (NEW!)" : "UPDATE GAME") : (ids[i] == PA_PASS) ? "GILLA PASS" : (ids[i] == PA_RESUME) ? "RESUME" : (ids[i] == PA_RESPAWN) ? "RESPAWN" : (ids[i] == PA_MIC ? (g_vcMuted ? "UNMUTE MIC" : "MUTE MIC") : (ids[i] == PA_INFO ? "NET INFO" : (ids[i] == PA_NAME ? "SET NAME" : (ids[i] == PA_MENU ? "MAIN MENU" : "QUIT GAME"))));
		menu_btn(b, 20, (float)(PAUSE_Y0 + i * PAUSE_STEP), 280, (float)PAUSE_H, lab, 2, i == g_pauseSel);
	}
	vb_text(b, 8, 232, 1, "D-PAD + A OR TAP    B / START: RESUME", C_GREY);
	vb_flush(b, g_uiStart);
}

/* ---------------------------------------------------------------------------
 *  THE SHOP (bottom screen).  Tabs HATS / FACE, six rows each: row 0 takes the item off, rows 1..5 are the items.
 * ------------------------------------------------------------------------- */
#define SHOP_TAB_Y    38
#define SHOP_TAB_H    24
#define SHOP_ROW_Y0   66
#define SHOP_ROW_STEP 17

static void shop_close(void)
{
	g_shopOpen = false;
	g_touchOwner = 0;
}

static void shop_frame(u32 down)
{
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	bool act = false;
	if (g_shopMsgT > 0) g_shopMsgT--;
	if (down & KEY_B) { shop_close(); return; }
	if (down & KEY_DUP)   g_shopSel = (g_shopSel + COS_PER_SLOT) % (COS_PER_SLOT + 1);
	if (down & KEY_DDOWN) g_shopSel = (g_shopSel + 1) % (COS_PER_SLOT + 1);
	if (down & (KEY_DLEFT | KEY_DRIGHT)) shop_set_tab(1 - g_shopTab);
	if (down & KEY_A) act = true;
	if (down & KEY_X) {                                   /* equip / take off the VOID GORILLA */
		if (!pass_has_form()) shop_say("CLAIM TIER 10 TO GET THE VOID GORILLA");
		else { g_pass.formOn ^= 1; g_passDirty = true; g_passDelay = 30; shop_say(g_pass.formOn ? "VOID GORILLA EQUIPPED" : "NORMAL GORILLA"); }
	}
	if (tap) {
		if (hit(tp.px, tp.py, 222, 4, 92, 26)) { shop_close(); return; }
		else if (tp.py >= SHOP_TAB_Y && tp.py < SHOP_TAB_Y + SHOP_TAB_H + 2) {
			int t = tp.px < 160 ? 0 : 1;
			if (t != g_shopTab) shop_set_tab(t);
		} else if (tp.py >= SHOP_ROW_Y0) {
			int row = (tp.py - SHOP_ROW_Y0) / SHOP_ROW_STEP;
			if (row >= 0 && row <= COS_PER_SLOT) {
				if (row == g_shopSel) act = true; else g_shopSel = row;      /* first tap selects (you see it on your gorilla), second tap buys / wears */
			}
		}
	}
	if (act) shop_act();
}

static void shop_ui_build(void)
{
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	char buf[64];
	const Col dark = { 0.05f, 0.04f, 0.02f, 1.0f };
	const Col gold = { 0.85f, 0.65f, 0.10f, 1.0f };
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "SHOP", C_YELLOW);
	vb_rect(b, 84, 9, 16, 16, C_YELLOW);
	vb_rect(b, 87, 12, 10, 10, gold);
	snprintf(buf, sizeof(buf), "%u", (unsigned)g_wal.coins);
	vb_text(b, 106, 10, 2, buf, C_WHITE);
	vb_rect(b, 222, 4, 92, 24, C_YELLOW);
	vb_text_c(b, 268, 8, 2, "CLOSE", dark, false);

	for (int t = 0; t < CS_SLOTS; t++) {
		float x = 6.0f + (float)t * 158.0f;
		bool sel = (t == g_shopTab);
		vb_rect(b, x, SHOP_TAB_Y, 150, SHOP_TAB_H, sel ? C_YELLOW : C_PANEL);
		vb_text_c(b, x + 75.0f, SHOP_TAB_Y + 5, 2, k_cosTab[t], sel ? dark : C_GREY, false);
	}

	const int worn = (g_shopTab == CS_HAT) ? g_wal.hat : g_wal.face;
	for (int i = 0; i <= COS_PER_SLOT; i++) {
		float y = (float)(SHOP_ROW_Y0 + i * SHOP_ROW_STEP);
		bool sel = (i == g_shopSel);
		if (sel) vb_rect(b, 5, y - 1, 310, 18, C_YELLOW);
		vb_rect(b, 6, y, 308, 16, sel ? C_PANEL2 : C_PANEL);
		int id = i ? cos_id(g_shopTab, i) : -1;
		vb_text(b, 14, y, 2, i ? k_cos[id].name : "NOTHING", C_CREAM);
		const char *st = NULL;
		Col sc = C_CREAM;
		if (i == 0) { if (worn == 0) { st = "WORN"; sc = C_GREEN; } }
		else if (worn == i) { st = "WORN"; sc = C_GREEN; }
		else if (cos_owned(id)) { st = "OWNED"; sc = C_CREAM; }
		if (st) {
			vb_text(b, 306.0f - (float)text_w(st, 2), y, 2, st, sc);
		} else if (i > 0 && k_cos[id].price <= 0) {
			vb_text(b, 306.0f - (float)text_w("PASS ONLY", 2), y, 2, "PASS ONLY", C_GREY);
		} else if (i > 0) {
			snprintf(buf, sizeof(buf), "%d", k_cos[id].price);
			float w = (float)text_w(buf, 2);
			vb_text(b, 306.0f - w, y, 2, buf, g_wal.coins >= (u32)k_cos[id].price ? C_GREEN : C_RED);
			vb_rect(b, 306.0f - w - 18.0f, y + 2, 12, 12, C_YELLOW);
			vb_rect(b, 306.0f - w - 16.0f, y + 4, 8, 8, gold);
		}
	}
	vb_text(b, 6, 224, 1, "D-PAD OR TAP   A OR TAP TWICE: BUY / WEAR", C_GREY);
	vb_text(b, 6, 232, 1, g_shopMsgT > 0 ? g_shopMsg : "B: CLOSE   X: VOID GORILLA ON/OFF", g_shopMsgT > 0 ? C_YELLOW : C_GREY);
	vb_flush(b, g_uiStart);
}

/* ---------------------------------------------------------------------------
 *  THE GILLA PASS SCREEN (bottom: the 15 tiers, top: your progress and the selected reward)
 * ------------------------------------------------------------------------- */
#define PASS_ROW_Y0   40
#define PASS_ROW_STEP 30
#define PASS_ROWS     5

static void pass_reward_name(int t, char *out, size_t n)
{
	const PassReward *r = &k_passRw[t];
	switch (r->type) {
	case PR_COINS: snprintf(out, n, "%d COINS", r->val); break;
	case PR_HAT:   snprintf(out, n, "HAT: %s", k_cos[cos_id(CS_HAT, r->val)].name); break;
	case PR_FACE:  snprintf(out, n, "FACE: %s", k_cos[cos_id(CS_FACE, r->val)].name); break;
	default:       snprintf(out, n, "VOID GORILLA SKIN + HAMMER"); break;
	}
}

static void pass_say(const char *s)
{
	snprintf(g_passMsg, sizeof(g_passMsg), "%s", s);
	g_passMsgT = 150;
}

static void pass_try_claim(void)
{
	int r = pass_claim(g_passSel);
	if (r > 0) {
		char nm[40], m[48];
		pass_reward_name(g_passSel, nm, sizeof(nm));
		snprintf(m, sizeof(m), "CLAIMED: %.30s", nm);
		pass_say(m);
	} else if (r == 0) pass_say("NOT UNLOCKED YET - KEEP PLAYING");
	else pass_say("ALREADY CLAIMED");
}

static void pass_toggle_form(void)
{
	if (!pass_has_form()) { pass_say("CLAIM TIER 10 TO GET THE VOID GORILLA"); return; }
	g_pass.formOn ^= 1;
	g_passDirty = true;
	g_passDelay = 30;
	pass_say(g_pass.formOn ? "VOID GORILLA EQUIPPED (HAMMER AS MONSTER)" : "NORMAL GORILLA");
}

static void pass_frame(u32 down)
{
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	bool act = false;
	if (g_passMsgT > 0) g_passMsgT--;
	if (down & KEY_B) { g_passOpen = false; return; }
	if (down & KEY_DUP)   g_passSel = (g_passSel + PASS_TIERS - 1) % PASS_TIERS;
	if (down & KEY_DDOWN) g_passSel = (g_passSel + 1) % PASS_TIERS;
	if (down & KEY_A) act = true;
	if (down & KEY_X) pass_toggle_form();
	if (tap) {
		if (hit(tp.px, tp.py, 248, 196, 66, 30)) { g_passOpen = false; return; }
		else if (hit(tp.px, tp.py, 6, 196, 96, 30)) act = true;
		else if (hit(tp.px, tp.py, 108, 196, 134, 30)) pass_toggle_form();
		else if (hit(tp.px, tp.py, 288, PASS_ROW_Y0, 28, 70)) g_passSel = clampi(g_passSel - 1, 0, PASS_TIERS - 1);
		else if (hit(tp.px, tp.py, 288, PASS_ROW_Y0 + 80, 28, 70)) g_passSel = clampi(g_passSel + 1, 0, PASS_TIERS - 1);
		else if (tp.px < 286 && tp.py >= PASS_ROW_Y0 && tp.py < PASS_ROW_Y0 + PASS_ROWS * PASS_ROW_STEP) {
			int row = g_passTop + (tp.py - PASS_ROW_Y0) / PASS_ROW_STEP;
			if (row >= 0 && row < PASS_TIERS) { if (row == g_passSel) act = true; else g_passSel = row; }
		}
	}
	if (g_passSel < g_passTop) g_passTop = g_passSel;
	if (g_passSel >= g_passTop + PASS_ROWS) g_passTop = g_passSel - PASS_ROWS + 1;
	g_passTop = clampi(g_passTop, 0, PASS_TIERS - PASS_ROWS);
	if (act) pass_try_claim();
}

static void pass_hud_build(void)
{
	VBuf *b = &g_hudB;
	vb_init(b, g_hudStart, HUD_VERTS);
	char buf[96], nm[48];
	int lv = pass_level();
	vb_rect(b, 0, 0, 400, 240, (Col){ 0.0f, 0.0f, 0.0f, 0.84f });
	vb_text_c(b, 200, 8, 4, "GILLA PASS", C_YELLOW, true);
	if (lv >= PASS_TIERS) snprintf(buf, sizeof(buf), "ALL %d TIERS UNLOCKED", PASS_TIERS);
	else snprintf(buf, sizeof(buf), "TIER %d   %d / %d XP TO THE NEXT", lv, (int)(g_pass.xp % XP_PER_TIER), XP_PER_TIER);
	vb_text_c(b, 200, 46, 1, buf, C_CREAM, true);
	vb_bar(b, 100, 58, 200, 9, lv >= PASS_TIERS ? 1.0f : (float)(g_pass.xp % XP_PER_TIER) / (float)XP_PER_TIER, C_GREEN);

	const int t = g_passSel;
	pass_reward_name(t, nm, sizeof(nm));
	snprintf(buf, sizeof(buf), "TIER %d REWARD", t + 1);
	vb_text_c(b, 200, 82, 1, buf, C_GREY, true);
	vb_text_c(b, 200, 94, text_w(nm, 2) <= 380 ? 2 : 1, nm, C_WHITE, true);
	bool claimed = ((g_pass.claimed >> t) & 1u) != 0;
	if (claimed) vb_text_c(b, 200, 116, 1, "CLAIMED", C_GREY, true);
	else if (lv > t) vb_text_c(b, 200, 116, 1, "READY - PRESS A TO CLAIM IT", C_GREEN, true);
	else { snprintf(buf, sizeof(buf), "LOCKED - NEEDS %d XP IN TOTAL", (t + 1) * XP_PER_TIER); vb_text_c(b, 200, 116, 1, buf, C_RED, true); }
	if (k_passRw[t].type == PR_FORM)
		vb_text_c(b, 200, 130, 1, "WEAR IT ANY TIME. AS MONSTER IT SMASHES WITH A HAMMER", C_CREAM, true);

	vb_text_c(b, 200, 152, 1, "HOW TO EARN XP", C_YELLOW, true);
	vb_text_c(b, 200, 164, 1, "EVERY 30 SECONDS YOU SURVIVE: +15", C_CREAM, true);
	vb_text_c(b, 200, 174, 1, "EVERY KILL: +40    EVERY ARM RIPPED OFF: +15", C_CREAM, true);
	vb_text_c(b, 200, 184, 1, "PLAY A ROUND: +20    WIN IT: +60", C_CREAM, true);
	snprintf(buf, sizeof(buf), "MONSTER FORM: %s", !pass_has_form() ? "LOCKED (TIER 10)" : (g_pass.formOn ? "VOID GORILLA" : "NORMAL"));
	vb_text_c(b, 200, 204, 1, buf, pass_has_form() ? C_GREEN : C_GREY, true);
	snprintf(buf, sizeof(buf), "COINS %u", (unsigned)g_wal.coins);
	vb_text_c(b, 200, 226, 1, buf, C_YELLOW, true);
	vb_flush(b, g_hudStart);
}

static void pass_ui_build(void)
{
	VBuf *b = &g_uiB;
	vb_init(b, g_uiStart, UI_VERTS);
	char buf[64], nm[48];
	const Col dark = { 0.05f, 0.04f, 0.02f, 1.0f };
	int lv = pass_level();
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "GILLA PASS", C_YELLOW);
	snprintf(buf, sizeof(buf), "TIER %d", lv);
	vb_text(b, 314.0f - (float)text_w(buf, 2), 10, 2, buf, C_WHITE);

	for (int i = 0; i < PASS_ROWS; i++) {
		int t = g_passTop + i;
		if (t >= PASS_TIERS) break;
		float y = (float)(PASS_ROW_Y0 + i * PASS_ROW_STEP);
		bool sel = (t == g_passSel), unlocked = lv > t, claimed = ((g_pass.claimed >> t) & 1u) != 0;
		if (sel) vb_rect(b, 5, y - 1, 280, 30, C_YELLOW);
		vb_rect(b, 6, y, 278, 28, sel ? C_PANEL2 : C_PANEL);
		snprintf(buf, sizeof(buf), "%d", t + 1);
		vb_text(b, 12, y + 6, 2, buf, unlocked ? C_YELLOW : C_GREY);
		pass_reward_name(t, nm, sizeof(nm));
		vb_text(b, 48, y + 4, 1, nm, claimed ? C_GREY : C_WHITE);
		if (claimed) vb_text(b, 48, y + 15, 1, "CLAIMED", C_GREY);
		else if (unlocked) vb_text(b, 48, y + 15, 1, "READY - PRESS A TO CLAIM", C_GREEN);
		else { snprintf(buf, sizeof(buf), "LOCKED - %d XP", (t + 1) * XP_PER_TIER); vb_text(b, 48, y + 15, 1, buf, C_RED); }
	}
	vb_rect(b, 288, PASS_ROW_Y0, 28, 70, C_PANEL2);
	vb_text_c(b, 302, PASS_ROW_Y0 + 31, 1, "UP", C_YELLOW, false);
	vb_rect(b, 288, PASS_ROW_Y0 + 80, 28, 70, C_PANEL2);
	vb_text_c(b, 302, PASS_ROW_Y0 + 111, 1, "DN", C_YELLOW, false);

	bool canClaim = lv > g_passSel && !((g_pass.claimed >> g_passSel) & 1u);
	vb_rect(b, 6, 196, 96, 30, canClaim ? C_YELLOW : C_PANEL);
	vb_text_c(b, 54, 204, 2, "CLAIM", canClaim ? dark : C_GREY, false);
	vb_rect(b, 108, 196, 134, 30, C_PANEL2);
	vb_text_c(b, 175, 200, 1, "EQUIP VOID GORILLA", C_CREAM, false);
	vb_text_c(b, 175, 212, 1, !pass_has_form() ? "LOCKED" : (g_pass.formOn ? "EQUIPPED" : "NOT EQUIPPED"), pass_has_form() ? C_GREEN : C_GREY, false);
	vb_rect(b, 248, 196, 66, 30, C_PANEL2);
	vb_text_c(b, 281, 204, 2, "BACK", C_CREAM, false);
	vb_text(b, 6, 232, 1, g_passMsgT > 0 ? g_passMsg : "D-PAD OR TAP   A: CLAIM   X: FORM   B: BACK", g_passMsgT > 0 ? C_YELLOW : C_GREY);
	vb_flush(b, g_uiStart);
}

/* ---------------------------------------------------------------------------
 *  Input
 * ------------------------------------------------------------------------- */
static float g_selHold = 0.0f;
static bool  g_selFired = false;
static float g_stickYaw = 0.0f, g_stickPitch = 0.0f;   /* look from the sticks this frame (radians, applied every 1/60 s step) */
static float g_walkPhase = 0.0f;                        /* arm swing while walking */

/* radial dead zone + quadratic "boost" curve:  y = x + k*x*(1-x)  (y(1) = 1) */
static void shape_stick(int dx, int dy, float full, float dead, float boost, float *ox, float *oy)
{
	float fx = (float)dx, fy = (float)dy;
	float m = sqrtf(fx * fx + fy * fy);
	if (m <= dead) { *ox = 0.0f; *oy = 0.0f; return; }
	float t = clampf((m - dead) / (full - dead), 0.0f, 1.0f);
	t = t + boost * t * (1.0f - t);
	t = clampf(t, 0.0f, 1.0f);
	*ox = (fx / m) * t;
	*oy = (fy / m) * t;
}

static void read_cstick(circlePosition *cs)
{
	cs->dx = 0; cs->dy = 0;
#ifdef HAVE_IRRST
	if (g_irrstOn) irrstCstickRead(cs);
#else
	if (hidCstickRead) hidCstickRead(cs);
#endif
}

/* is anything grabbable within reach of hand h?  (a surface it touches, a football, a loose body part, or - as the monster - a runner) */
static bool grabbable_near(int h)
{
	const Actor *me = &g_act[0];
	if (!me->alive || me->armOff[h]) return false;
	const Hand *hd = &me->hand[h];
	if (hd->contact || hd->grabbed) return true;
	if (ball_near_hand(hd->H) || part_near_hand(hd->H)) return true;
	if (me->monster && g_phase == PH_RUNNING) {
		for (int i = 1; i < NUM_ACTORS; i++) {
			const Actor *v = &g_act[i];
			if (!v->alive || v->monster || (v->holder >= 0 && v->holder != 0)) continue;
			if (v3len(v3sub(v->pos, hd->H)) < MONSTER_GRAB_R && los(hd->H, v->pos)) return true;
		}
	}
	return false;
}

/* ---- trigger grab ----
 * The two shoulder triggers of one side move that hand up (L / R) and down (ZL / ZR).  Pressing BOTH at the same moment
 * (or within a few frames of each other) does not move the arm: it TOGGLES grab for that hand.  A single trigger moves the
 * hand right away (no waiting); if the second trigger then follows within TRIG_CHORD_FRAMES frames it was a grab, and the
 * hand is put back to the height it had before the press.  Old 3DS (only L and R): each trigger lowers its hand and toggles grab if something is in reach. */
#define TRIG_CHORD_FRAMES 5
static int  g_trigAge[4];                       /* frames each trigger has been held: L, ZL, R, ZR */
static bool g_trigChord[2];                     /* a "both triggers" press is in progress (arm stays still until both are let go) */
static float g_trigY[2];                       /* hand height before a trigger press began (put back if the press turns out to be a grab) */

/* Turns hardware state into a GameInput + this frame's D-Pad yaw change */
static void read_input(GameInput *in, float *dpadYaw, float *dpadPitch, u32 down, u32 held)
{
	memset(in, 0, sizeof(*in));
	*dpadYaw = 0.0f;
	*dpadPitch = 0.0f;
	g_stickYaw = 0.0f;
	g_stickPitch = 0.0f;

	if (g_o3ds) {                               /* an old 3DS has no ZL / ZR (and no C-Stick) */
		held &= ~(u32)(KEY_ZL | KEY_ZR);
		down &= ~(u32)(KEY_ZL | KEY_ZR);
	}

	/* X = jump (the control scheme is changed in the menu: CTRL tab) */
	in->jump = (down & KEY_X) != 0;

	/* SELECT: tap = recenter, hold 1.5 s = calibrate gyro */
	if (down & KEY_SELECT) { g_act[0].yaw = 0.0f; g_act[0].pitch = 0.0f; }
	if (held & KEY_SELECT) {
		g_selHold += DT;
		if (g_selHold >= 1.5f && !g_selFired && g_calStage == 0) { start_calibration(); g_selFired = true; }
	} else { g_selHold = 0.0f; g_selFired = false; }

	if (down & KEY_Y) {                         /* at the shop counter Y opens the shop, otherwise MANUAL <-> AUTO-RESET arms */
		if (shop_in_zone()) {
			shop_open();
			g_touchOwner = 0;
		} else if (walk_style()) {
			set_msg("ARM MODE: ARM PUSH ONLY", 90);
		} else if (g_o3ds) {
			set_msg("OLD 3DS: AUTO-RESET ALWAYS ON", 90);
		} else {
			g_set.autoReset ^= 1;
			mark_dirty();
			set_msg(g_set.autoReset ? "ARM MODE: AUTO-RESET" : "ARM MODE: MANUAL", 90);
		}
	}

	/* D-Pad turning (not in D-PAD WALK: there the D-Pad walks) */
	if (g_set.moveStyle != MOVE_DPAD) {
	if (g_set.dpadMode == DPAD_SMOOTH) {
		if (held & KEY_DLEFT)  *dpadYaw += DPAD_TURN_DPS * DEG2RAD * DT;
		if (held & KEY_DRIGHT) *dpadYaw -= DPAD_TURN_DPS * DEG2RAD * DT;
	} else {
		float step = (g_set.dpadMode == DPAD_SNAP45 ? 45.0f : 90.0f) * DEG2RAD;
		if (down & KEY_DLEFT)  *dpadYaw += step;
		if (down & KEY_DRIGHT) *dpadYaw -= step;
	}

	/* D-Pad Up / Down: look up / down */
	if (held & KEY_DUP)   *dpadPitch += DPAD_PITCH_DPS * DEG2RAD * DT;
	if (held & KEY_DDOWN) *dpadPitch -= DPAD_PITCH_DPS * DEG2RAD * DT;
	}

	/* triggers.  NEW 3DS: L / R raise, ZL / ZR lower that hand, and BOTH triggers of one side together toggle GRAB for that hand.
	 * OLD 3DS: L / R hold that hand down, and a press also toggles grab for it, but only when something is in reach (or to let
	 * go).  A / B do not grab (except in the walking styles, where L / ZL are busy pulling arms apart). */
	{
		const int prevAge[4] = { g_trigAge[0], g_trigAge[1], g_trigAge[2], g_trigAge[3] };
		g_trigAge[0] = (held & KEY_L)  ? g_trigAge[0] + 1 : 0;
		g_trigAge[1] = (held & KEY_ZL) ? g_trigAge[1] + 1 : 0;
		g_trigAge[2] = (held & KEY_R)  ? g_trigAge[2] + 1 : 0;
		g_trigAge[3] = (held & KEY_ZR) ? g_trigAge[3] + 1 : 0;
		for (int h = 0; h < 2; h++)                 /* a new press starts: remember where the hand was */
			if (prevAge[2 * h] == 0 && prevAge[2 * h + 1] == 0 && (g_trigAge[2 * h] > 0 || g_trigAge[2 * h + 1] > 0))
				g_trigY[h] = g_act[0].hand[h].y;
		bool toggle[2] = { false, false };
		if (walk_style()) {
			g_trigChord[0] = g_trigChord[1] = false;
		} else if (g_o3ds) {                        /* old 3DS: a press toggles grab only if something is in reach (or to let go) */
			g_trigChord[0] = g_trigChord[1] = false;
			toggle[0] = (down & KEY_L) && (g_grabTog[0] || grabbable_near(0));
			toggle[1] = (down & KEY_R) && (g_grabTog[1] || grabbable_near(1));
		} else {
			for (int h = 0; h < 2; h++) {           /* L + ZL = left hand, R + ZR = right hand */
				int a = g_trigAge[2 * h], b = g_trigAge[2 * h + 1];
				if (a > 0 && b > 0) {
					if (!g_trigChord[h] && abs(a - b) < TRIG_CHORD_FRAMES) { g_trigChord[h] = true; toggle[h] = true; g_act[0].hand[h].y = g_trigY[h]; }   /* it was a grab: undo the little bit the arm moved */
				} else if (a == 0 && b == 0) g_trigChord[h] = false;
			}
		}
		if (g_o3ds) {
			in->ydir[0] = (held & KEY_L) ? -1 : 0;  /* old 3DS: L / R hold that hand down (it springs back to ready when let go) */
			in->ydir[1] = (held & KEY_R) ? -1 : 0;
		} else {
			for (int h = 0; h < 2; h++) {
				bool up = g_trigAge[2 * h] > 0, dn = g_trigAge[2 * h + 1] > 0;      /* the arm moves the moment a trigger goes down */
				if (g_trigChord[h]) up = dn = false;
				in->ydir[h] = (up ? 1 : 0) + (dn ? -1 : 0);
			}
		}
		/* GRAB = a toggle per hand: press once to grab (a surface, a football, a body part, a runner), press again to let go. */
		if (!g_act[0].alive) grab_clear();
		else {
			if (toggle[0]) g_grabTog[0] = !g_grabTog[0];
			if (toggle[1]) g_grabTog[1] = !g_grabTog[1];
			if (walk_style()) {                     /* walking styles only: A = right hand, B = left hand */
				if (down & KEY_B) g_grabTog[0] = !g_grabTog[0];
				if (down & KEY_A) g_grabTog[1] = !g_grabTog[1];
			}
		}
	}
	in->grabA = false;
	in->grabH[0] = g_grabTog[0];
	in->grabH[1] = g_grabTog[1];

	/* sticks + touch */
	circlePosition cp, cs;
	hidCircleRead(&cp);
	read_cstick(&cs);
	if (g_o3ds) { cs.dx = 0; cs.dy = 0; }
	bool touching = (held & KEY_TOUCH) != 0;
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	if (touching) { hidTouchRead(&tp); g_touchX = tp.px; g_touchY = tp.py; }

	/* who owns a new touch: the menu button / menu, or the arms */
	if (down & KEY_TOUCH) {
		int px = tp.px, py = tp.py;
		if (in_mic_button(px, py))      { voice_toggle_mute(); g_touchOwner = 2; }
		else if (in_hide_button(px, py)) { g_hideUI = !g_hideUI; if (g_hideUI) g_menuOpen = false; g_touchOwner = 2; }
		else if (sbx_hit(px, py) >= 0) { sbx_press(sbx_hit(px, py)); g_touchOwner = 2; }
		else if (vote_hit(px, py) >= 0) { vote_cast(vote_hit(px, py)); g_touchOwner = 2; }
		else if (ripstrip_hit(px, py) >= 0) { g_ripSel = ripstrip_hit(px, py); g_touchOwner = 2; }
		else if (in_menu_button(px, py)) { g_menuOpen = !g_menuOpen; g_touchOwner = 2; }
		else if (ui_visible())          { ui_tap(px, py);          g_touchOwner = 2; }
		else                            { g_touchOwner = 1; }
	}
	if (!touching) g_touchOwner = 0;
	bool armTouch = touching && g_touchOwner == 1;

	float tx = 0.0f, tz = 0.0f;
	if (armTouch) {
		tx = ((float)tp.px - 160.0f) / 160.0f;
		tz = (120.0f - (float)tp.py) / 120.0f;
	}
	float dz = st_deadzone();
	float padX, padZ, csX, csZ;
	shape_stick(cp.dx, cp.dy, CPAD_FULL, dz * CPAD_FULL, CPAD_BOOST, &padX, &padZ);
	shape_stick(cs.dx, cs.dy, CSTICK_FULL, dz * CSTICK_FULL, st_csBoost() - 1.0f, &csX, &csZ);
	int L = g_set.stickSwap ? 1 : 0, R = 1 - L;       /* L = hand driven by the Circle Pad */

	if (walk_style()) {
		/* ---- WALKING STYLES.  Every one of them ends in the same GameInput: a walk direction (length <= 1) and the same
		 *      assisted arms, so no style is faster, stronger or more precise than another. ---- */
		const bool swap = g_set.stickSwap && !g_o3ds;          /* SWAPPED = C-Stick walks, Circle Pad looks (left-handed) */
		float wpx, wpz, wcx, wcz;                                /* a plain straight response: every stick feels and caps the same */
		shape_stick(cp.dx, cp.dy, CPAD_FULL, dz * CPAD_FULL, 0.0f, &wpx, &wpz);
		shape_stick(cs.dx, cs.dy, CSTICK_FULL, dz * CSTICK_FULL, 0.0f, &wcx, &wcz);
		float mvx = 0.0f, mvz = 0.0f, lkx = 0.0f, lky = 0.0f;
		if (g_set.moveStyle == MOVE_DPAD) {
			if (held & KEY_DRIGHT) mvx += 1.0f;
			if (held & KEY_DLEFT)  mvx -= 1.0f;
			if (held & KEY_DUP)    mvz += 1.0f;
			if (held & KEY_DDOWN)  mvz -= 1.0f;
			lkx = clampf(wpx + wcx, -1.0f, 1.0f);
			lky = clampf(wpz + wcz, -1.0f, 1.0f);
		} else if (swap) {
			mvx = wcx; mvz = wcz; lkx = wpx; lky = wpz;
		} else {
			mvx = wpx; mvz = wpz; lkx = wcx; lky = wcz;
		}
		float ml = sqrtf(mvx * mvx + mvz * mvz);
		if (ml > 1.0f) { mvx /= ml; mvz /= ml; ml = 1.0f; }      /* diagonals are no faster */
		in->walker = true;
		in->wx = mvx;
		in->wz = mvz;
		{                                                        /* stick look: the same top turn rate for everybody */
			float rate = st_lookdps() * DEG2RAD * DT;
			g_stickYaw = -lkx * rate;
			g_stickPitch = (g_set.invertY ? -lky : lky) * rate;
		}

		/* arms: they rest at your sides and swing a little as you walk.  A / B reach out and grab (the hands follow where
		 * you look up / down); while you hold somebody, L / ZL pulls your arms apart (that is how you rip them). */
		const Actor *me = &g_act[0];
		const bool pull = (held & (KEY_L | KEY_ZL)) != 0;
		const bool holding = me->hand[0].held >= 0 || me->hand[1].held >= 0;
		g_walkPhase += ml * 4.0f * DT;
		if (g_walkPhase > 2.0f * PI_F) g_walkPhase -= 2.0f * PI_F;
		in->useY = true;
		in->ydir[0] = in->ydir[1] = 0;
		in->grabH[0] = g_grabTog[0];
		in->grabH[1] = g_grabTog[1];
		for (int h = 0; h < 2; h++) {
			float side = (h == 0) ? -1.0f : 1.0f;
			float sw = sinf(g_walkPhase + (h ? PI_F : 0.0f)) * 0.30f * ml;
			in->sx[h] = side * 0.22f;
			in->sz[h] = 0.10f + sw;
			in->yset[h] = -0.05f;
		}
		{
			float ry = clampf(sinf(me->pitch) * 1.2f, -0.8f, 0.9f);
			for (int h = 0; h < 2; h++) {
				if (!g_grabTog[h]) continue;               /* only a hand that is set to grab reaches out */
				in->sx[h] = (h == 0 ? -0.20f : 0.20f);
				in->sz[h] = 1.0f;
				in->yset[h] = ry;
			}
		}
		if (pull && holding) {
			for (int h = 0; h < 2; h++) {
				in->sx[h] = (h == 0 ? -1.0f : 1.0f);
				in->sz[h] = 0.30f;
				in->yset[h] = 0.20f;
			}
		}
		in->grabA = false;
		return;
	}

	switch (eff_scheme()) {
	case SCHEME_DUAL:
		in->sx[L] = padX; in->sz[L] = padZ;
		in->sx[R] = csX;  in->sz[R] = csZ;
		break;
	case SCHEME_PADTOUCH:
		in->sx[L] = padX; in->sz[L] = padZ;
		in->sx[R] = tx;   in->sz[R] = tz;
		break;
	default: /* SCHEME_ALTTOUCH */
		if (armTouch) {
			if (tp.px < 160) { in->sx[0] = ((float)tp.px - 80.0f) / 80.0f;  in->sz[0] = tz; }
			else             { in->sx[1] = ((float)tp.px - 240.0f) / 80.0f; in->sz[1] = tz; }
		}
		break;
	}
}

/* ---------------------------------------------------------------------------
 *  Rendering
 * ------------------------------------------------------------------------- */
static int uLoc_mvp, uLoc_tint;
static const float k_white[4] = { 1, 1, 1, 1 };

static V3    g_camEye;                      /* where the camera is this frame (you, or the spectator view) */
static float g_camYaw, g_camPitch;
static V3    g_specPos;
static bool  g_specInit = false;

static V3    g_camFwd, g_camRight, g_camUp;
static float g_tanV = 0.8f, g_tanH = 1.3f, g_secV = 1.3f, g_secH = 1.6f;

/* once per frame: the camera's axes and view pyramid, used to skip what you can not see */
static void update_view(void)
{
	float cy = cosf(g_camYaw), sy = sinf(g_camYaw), cp = cosf(g_camPitch), sp = sinf(g_camPitch);
	g_camFwd = v3(-sy * cp, sp, -cy * cp);
	g_camRight = v3(cy, 0.0f, -sy);
	g_camUp = v3cross(g_camRight, g_camFwd);
	g_tanV = tanf(0.5f * g_fovCur * DEG2RAD) * 1.10f;               /* a little slack (screen shake, 3D eyes) */
	g_tanH = g_tanV * C3D_AspectRatioTop;
	g_secV = sqrtf(1.0f + g_tanV * g_tanV);
	g_secH = sqrtf(1.0f + g_tanH * g_tanH);
}

/* could a ball of this radius at p be on screen at all? */
static bool in_view(V3 p, float rad)
{
	V3 d = v3sub(p, g_camEye);
	float z = v3dot(d, g_camFwd);
	if (z < -rad) return false;
	float zz = fmaxf(z, 0.0f);
	if (fabsf(v3dot(d, g_camRight)) > zz * g_tanH + rad * g_secH) return false;
	if (fabsf(v3dot(d, g_camUp)) > zz * g_tanV + rad * g_secV) return false;
	return true;
}

/* sphere detail for something at p: 0 smooth (close) .. 2 rough (far).  `extra` makes small parts rougher;
 * g_quality makes everything rougher when the game is struggling. */
static int lod_at(V3 p, int extra)
{
	float d = v3len(v3sub(p, g_camEye));
	int l = (d < 3.0f) ? 0 : ((d < 9.0f) ? 1 : 2);
	l += extra + g_quality;
	return l > 2 ? 2 : l;
}

static void draw_range(const M4 *mvp, int tex, int first, int count, const float tint[4])
{
	if (count <= 0) return;
	C3D_Mtx cm;
	m4_to_c3d(mvp, &cm);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, uLoc_mvp, &cm);
	C3D_FVUnifSet(GPU_VERTEX_SHADER, uLoc_tint, tint[0], tint[1], tint[2], tint[3]);
	C3D_TexBind(0, &g_tex[tex]);
	C3D_DrawArrays(GPU_TRIANGLES, first, count);
}

static void draw_cube(const M4 *vp, const M4 *model, int tex, const float tint[4])
{
	M4 mvp = m4_mul(vp, model);
	draw_range(&mvp, tex, g_cubeStart, 36, tint);
}

/* Blob shadow on the surface under p (works on the ramps too) */
static void draw_shadow(const M4 *vp, V3 p, float radius, float strength)
{
	float gy;
	V3 n;
	if (!ground_below(p, &gy, &n)) return;
	float h = fmaxf(0.0f, p.y - gy);
	float a = strength * clampf(1.0f - h / 6.0f, 0.0f, 1.0f);
	if (a < 0.03f) return;
	if (!in_view(v3(p.x, gy, p.z), radius * 1.4f + 0.3f)) return;
	float size = radius * 2.0f * (1.0f + 0.12f * h);
	V3 right = v3(1, 0, 0);
	V3 fwd = v3cross(right, n);
	V3 pos = v3(p.x, gy, p.z);
	pos = v3add(pos, v3mul(n, 0.02f));
	M4 m = m4_basis(v3mul(right, size), n, v3mul(fwd, size), pos);
	M4 mvp = m4_mul(vp, &m);
	float tint[4] = { 1, 1, 1, a };
	draw_range(&mvp, T_SHADOW, g_quadStart, 6, tint);
}

/* a blood splat / pool stuck to a floor or wall */
static void draw_blood(const M4 *vp, const Decal *d, int idx)
{
	if (!in_view(d->p, d->size + 0.3f)) return;
	if (g_quality >= 2 && d->size < 0.25f) return;
	float a = clampf(d->life / 4.0f, 0.0f, 1.0f) * 0.92f;
	V3 n = d->n;
	V3 t = (fabsf(n.y) < 0.9f) ? v3(0, 1, 0) : v3(1, 0, 0);
	V3 right = v3norm(v3cross(t, n));
	V3 fwd = v3cross(right, n);
	float c = cosf(d->ang), sn = sinf(d->ang);
	V3 r2 = v3add(v3mul(right, c), v3mul(fwd, sn));
	V3 f2 = v3sub(v3mul(fwd, c), v3mul(right, sn));
	V3 pos = v3add(d->p, v3mul(n, 0.012f + 0.0025f * (float)(idx % 8)));
	M4 m = m4_basis(v3mul(r2, d->size), n, v3mul(f2, d->size * d->asp), pos);
	M4 mvp = m4_mul(vp, &m);
	float tint[4] = { 1, 1, 1, a };
	draw_range(&mvp, T_BLOOD, g_quadStart, 6, tint);
}

static void draw_vignette(float intensity, float r, float g, float b, float fovDeg)
{
	if (intensity < 0.02f) return;
	float hh = STEREO_FOCAL * tanf(0.5f * fovDeg * DEG2RAD);
	float ww = hh * C3D_AspectRatioTop;
	M4 model = m4_basis(v3(ww, 0, 0), v3(0, hh, 0), v3(0, 0, 1), v3(0, 0, -STEREO_FOCAL));
	M4 mvp = m4_mul(&g_proj, &model);
	float tint[4] = { r, g, b, clampf(intensity, 0.0f, 1.0f) };
	draw_range(&mvp, T_WHITE, g_ringStart, 24, tint);
}

/* a pixel-coordinate layer (x right, y down) drawn flat at distance `focal` */
static void draw_layer(const M4 *proj, float focal, float fovDeg, float pxW, float pxH, int start, int count)
{
	if (count <= 0) return;
	float hh = focal * tanf(0.5f * fovDeg * DEG2RAD);
	float s = 2.0f * hh / pxH;
	M4 model = m4_basis(v3(s, 0, 0), v3(0, -s, 0), v3(0, 0, 1), v3(-0.5f * pxW * s, 0.5f * pxH * s, -focal));
	M4 mvp = m4_mul(proj, &model);
	draw_range(&mvp, T_FONT, start, count, k_white);
}

static void draw_sphere(const M4 *vp, V3 c, float radius, int lod, int tex, const float tint[4])
{
	lod = clampi(lod, 0, 2);
	M4 m = m4_basis(v3(2.0f * radius, 0, 0), v3(0, 2.0f * radius, 0), v3(0, 0, 2.0f * radius), c);
	M4 mvp = m4_mul(vp, &m);
	draw_range(&mvp, tex, g_sphereStart[lod], g_sphereCount[lod], tint);
}

/* a box stretched between two points (arm segment) */
static void draw_limb(const M4 *vp, V3 a, V3 b, float thick, int tex, const float tint[4])
{
	V3 d = v3sub(b, a);
	float len = v3len(d);
	if (len < 0.02f) return;
	V3 z = v3mul(d, 1.0f / len);
	V3 x = v3cross(v3(0, 1, 0), z);
	if (v3len(x) < 0.05f) x = v3cross(v3(1, 0, 0), z);
	x = v3norm(x);
	V3 y = v3cross(z, x);
	M4 m = m4_basis(v3mul(x, thick), v3mul(y, thick), v3mul(z, len), v3mul(v3add(a, b), 0.5f));
	draw_cube(vp, &m, tex, tint);
}

/* hand colour shell: 0 none, 1 touching, 2 hanging on a surface, 3 monster / holding someone */
static int hand_vstate(const Actor *a, int e, int h)
{
	if (a->hand[h].grabbed) return 2;
	if (a->hand[h].held >= 0) return 3;
	if (a->monster) return 3;
	if (e == 0 && a->hand[h].contact) return 1;
	return 0;
}

static const float k_state[4][4] = {
	{ 0, 0, 0, 0 },
	{ 1.00f, 0.95f, 0.15f, 0.50f },     /* yellow : touching a surface         */
	{ 1.00f, 0.50f, 0.05f, 0.60f },     /* orange : hanging on a surface       */
	{ 1.00f, 0.10f, 0.05f, 0.45f }      /* red    : monster / holding someone  */
};

/* ---- player model helpers ---- */

/* a point in a head's own frame (r / uh / fh = its axes, sc = stretch, k = size) */
static inline V3 head_pt(V3 hc, V3 r, V3 uh, V3 fh, V3 sc, float k, float x, float y, float z)
{
	return v3add(hc, v3add(v3mul(r, x * k * sc.x), v3add(v3mul(uh, y * k * sc.y), v3mul(fh, z * k * sc.z))));
}

/* an ellipsoid with its own axes (ax / ay / az are unit vectors, hx / hy / hz the half sizes) */
static void draw_ell(const M4 *vp, V3 c, V3 ax, V3 ay, V3 az, float hx, float hy, float hz, int lod, int tex, const float tint[4])
{
	lod = clampi(lod, 0, 2);
	M4 m = m4_basis(v3mul(ax, 2.0f * hx), v3mul(ay, 2.0f * hy), v3mul(az, 2.0f * hz), c);
	M4 mvp = m4_mul(vp, &m);
	draw_range(&mvp, tex, g_sphereStart[lod], g_sphereCount[lod], tint);
}

/* an organic arm segment: a long ellipsoid between two points (thick = its width; the ends overlap the joints) */
static void draw_limb_e(const M4 *vp, V3 a, V3 b, float thick, int lod, int tex, const float tint[4])
{
	V3 d = v3sub(b, a);
	float len = v3len(d);
	if (len < 0.02f) return;
	V3 y = v3mul(d, 1.0f / len);
	V3 x = v3cross(v3(0, 1, 0), y);
	if (v3len(x) < 0.05f) x = v3cross(v3(1, 0, 0), y);
	x = v3norm(x);
	V3 z = v3cross(y, x);
	lod = clampi(lod, 0, 2);
	M4 m = m4_basis(v3mul(x, thick), v3mul(y, len * 1.18f), v3mul(z, thick), v3mul(v3add(a, b), 0.5f));
	M4 mvp = m4_mul(vp, &m);
	draw_range(&mvp, tex, g_sphereStart[lod], g_sphereCount[lod], tint);
}

/* the VOID GORILLA's hammer: a wooden handle with a heavy steel head and purple glowing ends */
static void draw_hammer(const M4 *vp, const Actor *a, V3 off)
{
	static const float wood[4] = { 0.45f, 0.28f, 0.12f, 1.0f };
	const float bl = clampf(a->hamBlood / 6.0f, 0.0f, 1.0f);              /* the head turns red when it is bloody */
	const float steel[4] = { 0.38f + 0.27f * bl, 0.36f - 0.32f * bl, 0.48f - 0.44f * bl, 1.0f };
	static const float glow[4] = { 0.65f, 0.22f, 0.98f, 1.0f };
	V3 d = hammer_dir(a);
	V3 g = v3add(a->hand[1].H, off);
	V3 hc = v3add(g, v3mul(d, HAMMER_REACH));
	V3 sd = v3cross(v3(0, 1, 0), d);
	if (v3len(sd) < 0.05f) sd = v3(1, 0, 0);
	sd = v3norm(sd);
	draw_limb(vp, v3sub(g, v3mul(d, 0.12f)), hc, 0.07f, T_WHITE, wood);
	draw_limb(vp, v3sub(hc, v3mul(sd, 0.19f)), v3add(hc, v3mul(sd, 0.19f)), 0.22f, T_WHITE, steel);
	draw_limb(vp, v3add(hc, v3mul(sd, 0.19f)), v3add(hc, v3mul(sd, 0.25f)), 0.26f, T_WHITE, glow);
	draw_limb(vp, v3sub(hc, v3mul(sd, 0.19f)), v3sub(hc, v3mul(sd, 0.25f)), 0.26f, T_WHITE, glow);
}

/* Body pose = the frame the model is drawn in.  Normally the body stands upright and faces its yaw.  While the
 * monster pulls a held body apart, it is turned along the line between the monster's hands (head toward the
 * left hand), centred between them and stretched out like taffy: sc = how much it is stretched along / across
 * that line (the thickness shrinks as it gets longer, so the volume stays the same). */
typedef struct { V3 org, r, up, f, sc, arm[2]; bool stretched; } Pose;

static inline V3 pose_pt(const Pose *pz, float x, float y, float z)
{
	return v3add(pz->org, v3add(v3mul(pz->r, x * pz->sc.x), v3add(v3mul(pz->up, y * pz->sc.y), v3mul(pz->f, z * pz->sc.z))));
}

/* an ellipsoid fixed to the body: position and size follow the pose (and its stretch) */
static void draw_ellp(const M4 *vp, const Pose *pz, float x, float y, float z, float hx, float hy, float hz, int lod, int tex, const float tint[4])
{
	draw_ell(vp, pose_pt(pz, x, y, z), pz->r, pz->up, pz->f, hx * pz->sc.x, hy * pz->sc.y, hz * pz->sc.z, lod, tex, tint);
}

static void actor_pose(const Actor *a, int e, Pose *pz)
{
	pz->org = a->pos;
	pz->up = v3(0, 1, 0);
	pz->f = yaw_rot(v3(0, 0, 1), a->yaw);
	pz->r = yaw_rot(v3(1, 0, 0), a->yaw);
	pz->sc = v3(1, 1, 1);
	pz->arm[0] = pz->arm[1] = v3(0, 0, 0);
	pz->stretched = false;
	if (e == 0 || a->holder < 0 || a->stretch < 1.04f) return;       /* (you see your own body from the inside) */
	const Actor *m = &g_act[a->holder];
	V3 u = v3sub(m->hand[0].H, m->hand[1].H);
	if (v3len(u) < 0.2f) return;
	u = v3norm(u);
	if (m->hand[1].held == e && m->hand[1].part == PART_HEAD && !(m->hand[0].held == e && m->hand[0].part == PART_HEAD))
		u = v3mul(u, -1.0f);                                         /* the head stretches toward the hand that holds it */
	V3 hint = v3sub(m->pos, a->pos);
	hint.y = 0.0f;                                                   /* the face keeps looking at the monster */
	hint = (v3len(hint) > 0.05f) ? v3norm(hint) : pz->f;
	V3 r = v3cross(hint, u);
	if (v3len(r) < 0.1f) return;
	float b = clampf((a->stretch - 1.0f) / 0.4f, 0.0f, 1.0f);       /* slide from the held spot to dead centre between the hands */
	V3 mid = v3mul(v3add(m->hand[0].H, m->hand[1].H), 0.5f);
	pz->org = v3add(a->pos, v3mul(v3sub(mid, a->pos), b));
	pz->r = v3norm(r);
	pz->up = u;
	pz->f = v3cross(u, pz->r);
	float s = a->stretch, w = 1.0f / sqrtf(s);
	pz->sc = v3(w, s, w);
	pz->stretched = true;
	for (int h = 0; h < 2; h++) {                                    /* the arms ride along with their shoulders */
		V3 s1 = pose_pt(pz, h == 0 ? -SHOULDER_X : SHOULDER_X, SHOULDER_Y, 0.0f);
		pz->arm[h] = v3sub(s1, shoulder_pos(a, h));
	}
}

/* ---- cosmetics: hats and face items are built from a few boxes and ellipsoids in the head's own frame ---- */
typedef struct { const M4 *vp; V3 hc, r, uh, fh, sc; float k; int lod; } HeadCtx;
#define CT(R, G, B) ((const float[4]){ (R), (G), (B), 1.0f })

static void cx_ell(const HeadCtx *c, float x, float y, float z, float hx, float hy, float hz, const float *tint)
{
	draw_ell(c->vp, head_pt(c->hc, c->r, c->uh, c->fh, c->sc, c->k, x, y, z), c->r, c->uh, c->fh,
			 hx * c->k * c->sc.x, hy * c->k * c->sc.y, hz * c->k * c->sc.z, c->lod, T_WHITE, tint);
}

static void cx_box(const HeadCtx *c, float x, float y, float z, float hx, float hy, float hz, const float *tint)
{
	V3 p = head_pt(c->hc, c->r, c->uh, c->fh, c->sc, c->k, x, y, z);
	M4 m = m4_basis(v3mul(c->r, 2.0f * hx * c->k * c->sc.x), v3mul(c->uh, 2.0f * hy * c->k * c->sc.y),
					v3mul(c->fh, 2.0f * hz * c->k * c->sc.z), p);
	draw_cube(c->vp, &m, T_WHITE, tint);
}

static void cx_glasses(const HeadCtx *c, const float *lens, const float *frame, float lx, float ly)
{
	for (int s = -1; s <= 1; s += 2) {
		float fs = (float)s;
		cx_ell(c, fs * 0.050f, 0.016f, 0.144f, lx + 0.006f, ly + 0.006f, 0.012f, frame);      /* rim */
		cx_ell(c, fs * 0.050f, 0.016f, 0.150f, lx, ly, 0.014f, lens);                          /* lens */
		cx_box(c, fs * 0.100f, 0.022f, 0.070f, 0.004f, 0.006f, 0.066f, frame);                 /* arm over the ear */
	}
	cx_box(c, 0.0f, 0.024f, 0.152f, 0.012f, 0.006f, 0.008f, frame);                           /* bridge */
}

static void draw_cosmetics(const M4 *vp, V3 hc, V3 r, V3 uh, V3 fh, V3 sc, float k, int tier, int hat, int face)
{
	HeadCtx c = { vp, hc, r, uh, fh, sc, k, tier == 0 ? 1 : 2 };
	switch (hat) {
	case 1:                                                       /* TOP HAT */
		cx_ell(&c, 0.0f, 0.110f, -0.010f, 0.175f, 0.012f, 0.175f, CT(0.07f, 0.07f, 0.08f));
		cx_box(&c, 0.0f, 0.207f, -0.010f, 0.100f, 0.085f, 0.100f, CT(0.07f, 0.07f, 0.08f));
		cx_box(&c, 0.0f, 0.145f, -0.010f, 0.103f, 0.016f, 0.103f, CT(0.75f, 0.10f, 0.12f));
		break;
	case 2: {                                                     /* PARTY HAT: a stack of shrinking stripes */
		static const float ys[4] = { 0.115f, 0.170f, 0.225f, 0.280f };
		static const float rr[4] = { 0.100f, 0.078f, 0.055f, 0.032f };
		static const float hh[4] = { 0.035f, 0.045f, 0.045f, 0.045f };
		for (int i = 0; i < 4; i++)
			cx_ell(&c, 0.0f, ys[i], -0.005f, rr[i], hh[i], rr[i], (i & 1) ? CT(0.20f, 0.85f, 0.90f) : CT(0.95f, 0.25f, 0.65f));
		cx_ell(&c, 0.0f, 0.335f, -0.005f, 0.028f, 0.028f, 0.028f, CT(1.00f, 0.90f, 0.20f));
		break;
	}
	case 3: {                                                     /* CROWN */
		static const int sx[8] = { -1, 0, 1, 1, 1, 0, -1, -1 };
		static const int sz[8] = { -1, -1, -1, 0, 1, 1, 1, 0 };
		const float *gold = CT(1.00f, 0.80f, 0.15f);
		cx_box(&c, 0.0f, 0.118f, 0.0f, 0.103f, 0.030f, 0.103f, gold);
		for (int i = 0; i < 8; i++) {
			float hy = (sx[i] && sz[i]) ? 0.040f : 0.056f;
			cx_box(&c, (float)sx[i] * 0.090f, 0.148f + hy, (float)sz[i] * 0.090f, 0.016f, hy, 0.016f, gold);
		}
		cx_ell(&c, 0.0f, 0.118f, 0.106f, 0.017f, 0.017f, 0.012f, CT(0.90f, 0.05f, 0.10f));
		break;
	}
	case 4:                                                       /* BEANIE */
		cx_ell(&c, 0.0f, 0.075f, -0.020f, 0.158f, 0.115f, 0.152f, CT(0.85f, 0.15f, 0.15f));
		cx_ell(&c, 0.0f, 0.040f, -0.020f, 0.162f, 0.030f, 0.156f, CT(0.95f, 0.95f, 0.95f));
		cx_ell(&c, 0.0f, 0.195f, -0.020f, 0.040f, 0.040f, 0.040f, CT(0.95f, 0.95f, 0.95f));
		break;
	case 5:                                                       /* COWBOY HAT */
		cx_ell(&c, 0.0f, 0.100f, 0.0f, 0.235f, 0.012f, 0.215f, CT(0.50f, 0.32f, 0.14f));
		cx_ell(&c, 0.0f, 0.160f, -0.005f, 0.113f, 0.085f, 0.113f, CT(0.55f, 0.35f, 0.15f));
		cx_ell(&c, 0.0f, 0.125f, -0.005f, 0.117f, 0.014f, 0.117f, CT(0.20f, 0.12f, 0.06f));
		break;
	case 6:                                                       /* HALO: a ring of little gold beads over the head */
		for (int i = 0; i < 10; i++) {
			float an = (float)i * (2.0f * PI_F / 10.0f);
			cx_ell(&c, cosf(an) * 0.11f, 0.30f, sinf(an) * 0.11f - 0.01f, 0.020f, 0.016f, 0.020f, CT(1.00f, 0.90f, 0.35f));
		}
		break;
	case 7:                                                       /* DEVIL HORNS */
		for (int sd = -1; sd <= 1; sd += 2) {
			float fs = (float)sd;
			cx_ell(&c, fs * 0.080f, 0.150f, 0.020f, 0.032f, 0.045f, 0.032f, CT(0.75f, 0.05f, 0.08f));
			cx_ell(&c, fs * 0.100f, 0.205f, 0.020f, 0.024f, 0.040f, 0.024f, CT(0.75f, 0.05f, 0.08f));
			cx_ell(&c, fs * 0.118f, 0.250f, 0.020f, 0.015f, 0.032f, 0.015f, CT(0.55f, 0.03f, 0.05f));
		}
		break;
	case 8: {                                                     /* WIZARD HAT */
		static const float ys[4] = { 0.165f, 0.235f, 0.305f, 0.375f };
		static const float rr[4] = { 0.115f, 0.085f, 0.058f, 0.034f };
		cx_ell(&c, 0.0f, 0.110f, -0.005f, 0.210f, 0.012f, 0.195f, CT(0.30f, 0.12f, 0.55f));
		for (int i = 0; i < 4; i++) cx_ell(&c, 0.0f, ys[i], -0.005f, rr[i], 0.045f, rr[i], CT(0.38f, 0.16f, 0.70f));
		cx_ell(&c, 0.0f, 0.130f, -0.005f, 0.120f, 0.012f, 0.120f, CT(1.00f, 0.80f, 0.15f));
		cx_ell(&c, 0.0f, 0.425f, -0.005f, 0.026f, 0.026f, 0.026f, CT(1.00f, 0.90f, 0.20f));
		break;
	}
	default: break;
	}
	if (tier > 1) return;                                         /* far away: only the hat */
	switch (face) {
	case 1:                                                       /* SUNGLASSES */
		cx_glasses(&c, CT(0.03f, 0.03f, 0.04f), CT(0.06f, 0.06f, 0.07f), 0.043f, 0.034f);
		break;
	case 2:                                                       /* PINK SHADES */
		cx_glasses(&c, CT(0.95f, 0.25f, 0.50f), CT(0.60f, 0.05f, 0.25f), 0.043f, 0.036f);
		break;
	case 3:                                                       /* CLOWN NOSE */
		cx_ell(&c, 0.0f, -0.030f, 0.196f, 0.038f, 0.038f, 0.036f, CT(0.95f, 0.10f, 0.10f));
		cx_ell(&c, -0.012f, -0.016f, 0.226f, 0.010f, 0.008f, 0.006f, CT(1.00f, 0.75f, 0.75f));
		break;
	case 4:                                                       /* MUSTACHE */
		for (int s = -1; s <= 1; s += 2) {
			cx_ell(&c, (float)s * 0.030f, -0.066f, 0.182f, 0.040f, 0.014f, 0.017f, CT(0.22f, 0.12f, 0.06f));
			cx_ell(&c, (float)s * 0.068f, -0.056f, 0.168f, 0.018f, 0.016f, 0.014f, CT(0.22f, 0.12f, 0.06f));
		}
		break;
	case 5:                                                       /* EYE PATCH (over the left eye) */
		cx_ell(&c, -0.0465f, 0.014f, 0.150f, 0.040f, 0.036f, 0.012f, CT(0.03f, 0.03f, 0.04f));
		draw_limb(vp, head_pt(hc, r, uh, fh, sc, k, -0.0465f, 0.040f, 0.148f), head_pt(hc, r, uh, fh, sc, k, 0.105f, 0.085f, 0.070f),
				  0.012f * k, T_WHITE, CT(0.03f, 0.03f, 0.04f));
		draw_limb(vp, head_pt(hc, r, uh, fh, sc, k, -0.0465f, 0.000f, 0.148f), head_pt(hc, r, uh, fh, sc, k, -0.112f, 0.030f, 0.095f),
				  0.012f * k, T_WHITE, CT(0.03f, 0.03f, 0.04f));
		break;
	case 6:                                                       /* LASER SHADES */
		cx_glasses(&c, CT(1.00f, 0.05f, 0.05f), CT(0.06f, 0.06f, 0.07f), 0.043f, 0.034f);
		break;
	case 7:                                                       /* GOLD MONOCLE (right eye) */
		for (int i = 0; i < 8; i++) {
			float an = (float)i * (2.0f * PI_F / 8.0f);
			cx_ell(&c, 0.050f + cosf(an) * 0.046f, 0.016f + sinf(an) * 0.046f, 0.162f, 0.008f, 0.008f, 0.008f, CT(1.00f, 0.80f, 0.15f));
		}
		cx_box(&c, 0.100f, -0.030f, 0.140f, 0.003f, 0.040f, 0.003f, CT(1.00f, 0.80f, 0.15f));
		break;
	case 8:                                                       /* BATTLE SCAR over the left eye */
		cx_box(&c, -0.050f, 0.020f, 0.162f, 0.004f, 0.055f, 0.004f, CT(0.75f, 0.12f, 0.12f));
		for (int i = -1; i <= 1; i++) cx_box(&c, -0.050f, 0.020f + 0.028f * (float)i, 0.164f, 0.014f, 0.003f, 0.003f, CT(0.92f, 0.88f, 0.80f));
		break;
	default: break;
	}
}

/* Head, brow ridge, ears and the painted face.  hc = head centre, r / uh / fh = head axes, sc = stretch, k = size.
 * tier 0 = everything, 1 = no brow, 2 = just the head. */
/* the talking face, drawn on top of the head.  eyeL / eyeR / mouth = spots on the head (head's own frame),
 * w / h = half the size of the head.  Nothing is drawn while quiet, so the normal face shows. */
static void draw_talk(const M4 *vp, V3 hc, V3 r, V3 uh, V3 fh, V3 sc, float k, float talk,
                      const float *eyeL, const float *eyeR, const float *mouth, float w, float h)
{
	static const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	static const float black[4] = { 0.03f, 0.02f, 0.02f, 1.0f };
	static const float hole[4] = { 0.16f, 0.01f, 0.02f, 1.0f };
	static const float tongue[4] = { 0.85f, 0.30f, 0.35f, 1.0f };
	if (talk < 0.04f) return;
	const float er = w * (0.13f + 0.22f * talk);
	for (int i = 0; i < 2; i++) {
		const float *q = i ? eyeR : eyeL;
		draw_ell(vp, head_pt(hc, r, uh, fh, sc, k, q[0], q[1], q[2]), r, uh, fh,
		         er * k * sc.x, er * 1.15f * k * sc.y, er * 0.35f * k * sc.z, 1, T_WHITE, white);
		draw_ell(vp, head_pt(hc, r, uh, fh, sc, k, q[0], q[1], q[2] + er * 0.35f), r, uh, fh,
		         er * 0.45f * k * sc.x, er * 0.50f * k * sc.y, er * 0.15f * k * sc.z, 2, T_WHITE, black);
	}
	const float mw = w * (0.22f + 0.16f * talk), mh = h * (0.03f + 0.40f * talk), md = w * 0.08f;
	const float my = mouth[1] - mh * 0.45f;               /* the jaw drops as it opens */
	draw_ell(vp, head_pt(hc, r, uh, fh, sc, k, mouth[0], my, mouth[2]), r, uh, fh,
	         mw * k * sc.x, mh * k * sc.y, md * k * sc.z, 1, T_WHITE, hole);
	if (talk > 0.4f)
		draw_ell(vp, head_pt(hc, r, uh, fh, sc, k, mouth[0], my - mh * 0.5f, mouth[2] + md), r, uh, fh,
		         mw * 0.6f * k * sc.x, mh * 0.3f * k * sc.y, md * 0.5f * k * sc.z, 2, T_WHITE, tongue);
}

static bool g_headVoid = false;      /* draw_head: use the VOID GORILLA face */

static float mon_k(const Actor *a) { return a->monster ? (a->mform ? 1.45f : 1.25f) : 1.0f; }    /* the monster is bigger (the void form most) */

static void draw_head(const M4 *vp, V3 hc, V3 r, V3 uh, V3 fh, V3 sc, float k, int tier, bool monster, int fur, int hat, int face)
{
	static const float browTint[4] = { 0.50f, 0.45f, 0.42f, 1.0f };       /* the brow is the fur, just darker */
	draw_ell(vp, hc, r, uh, fh, 0.145f * k * sc.x, 0.155f * k * sc.y, 0.150f * k * sc.z, tier, fur, k_white);
	if (tier == 0)
		draw_ell(vp, head_pt(hc, r, uh, fh, sc, k, 0.0f, 0.042f, 0.140f), r, uh, fh, 0.098f * k * sc.x, 0.022f * k * sc.y, 0.042f * k * sc.z, 2, fur, browTint);
	if (tier <= 1) {
		for (int s = -1; s <= 1; s += 2)
			draw_ell(vp, head_pt(hc, r, uh, fh, sc, k, 0.152f * (float)s, 0.010f, -0.010f), r, uh, fh, 0.022f * k * sc.x, 0.046f * k * sc.y, 0.046f * k * sc.z, 2, fur, k_white);
		M4 m = m4_basis(v3mul(r, 0.29f * k * sc.x), v3mul(uh, 0.31f * k * sc.y), v3mul(fh, 0.30f * k * sc.z), hc);
		M4 mvp = m4_mul(vp, &m);
		draw_range(&mvp, g_headVoid ? T_FACE_V : (monster ? T_FACE_M : T_FACE), g_faceStart, g_faceCount, k_white);
	}
	if (hat || face) draw_cosmetics(vp, hc, r, uh, fh, sc, k, tier, hat, face);
}

/* The player model (same for you, the bots and the monster): a squat gorilla with a barrel chest and
 * belly, a head with brow ridge, ears and a painted face with a muzzle, thick jointed arms and round
 * fists.  (Like the real Gorilla Tag monkey it has no legs.)  You see your own body from the inside
 * (no head, no shoulder caps) so the camera stays clear.
 *
 * Detail drops with distance (and when the game is struggling), so a crowd stays cheap:
 *   tier 0 close  : everything
 *   tier 1 middle : one-piece torso, head + face + ears, box arms
 *   tier 2 far    : torso, head, arms, fists */
/* ---- your own models ---- */
static int g_mdlSkin = 0;          /* fur colour of the model being drawn: 0 = the colours in your file */
static int g_mdlLod = 0;           /* 0 = detailed, 1 = lighter (far away, or the game is struggling) */
static int g_mdlTalk = 0;          /* which talking face the head shows: 0 = quiet .. MDL_LEVELS-1 = yelling */
static int mdl_lod_at(V3 p) { return (g_quality > 1 || v3len(v3sub(p, g_camEye)) > (g_quality ? 2.0f : 4.0f)) ? 1 : 0; }
static void mdl_part(const M4 *vp, int ch, int part, V3 c, V3 ax, V3 ay, V3 az, const float tint[4])
{
	M4 m = m4_basis(ax, ay, az, c);
	M4 mvp = m4_mul(vp, &m);
	const int n = k_mdlCount[g_mdlLod][ch][part], fur = k_mdlFur[g_mdlLod][ch][part];
	int first = g_mdlStart + k_mdlFirst[g_mdlLod][ch][part];
	if (part == MP_HEAD) first += clampi(g_mdlTalk, 0, MDL_LEVELS - 1) * (n + fur);      /* every face is stored after the last */
	if (tint != k_white || g_mdlSkin <= 0) { draw_range(&mvp, T_WHITE, first, n, tint); return; }
	/* recoloured: draw the grey copy of the fur in the chosen colour, the rest (face, skin) as it is */
	const int *furColors = k_furColors[g_mdlSkin % 6];
	const float ft[4] = { (float)furColors[0] * (1.15f / 255.0f), (float)furColors[1] * (1.15f / 255.0f), (float)furColors[2] * (1.15f / 255.0f), 1.0f };
	draw_range(&mvp, T_WHITE, first + n, fur, ft);
	draw_range(&mvp, T_WHITE, first + fur, n - fur, k_white);
}

/* where the elbow of a model arm goes.  The model's own arm lengths are kept; the arm is only stretched (and then
 * made thicker to match) when the hand is further away than the model's arm can reach.  hint = which way it bends */
static V3 mdl_elbow(V3 S, V3 H, V3 hint, float La, float Lf, float *thick)
{
	V3 d = v3sub(H, S);
	const float dist = fmaxf(v3len(d), 1e-4f);
	const V3 axis = v3mul(d, 1.0f / dist);
	const float ratio = fmaxf(1.0f, dist / fmaxf(La + Lf, 0.05f));
	const float a = La * ratio, b = Lf * ratio;
	const float x = clampf((a * a - b * b + dist * dist) / (2.0f * dist), -a, a);
	V3 p = v3sub(hint, S);
	p = v3sub(p, v3mul(axis, v3dot(p, axis)));
	if (v3len(p) < 0.01f) p = v3sub(v3(0, -1, 0), v3mul(axis, -axis.y));
	*thick = fminf(1.7f, powf(ratio, 0.7f));
	return v3add(S, v3add(v3mul(axis, x), v3mul(v3norm(p), sqrtf(fmaxf(a * a - x * x, 0.0f)))));
}

/* axes for an arm piece that points along z.  up / fwd = the body's axes */
static void mdl_frame(V3 z, V3 up, V3 fwd, V3 *x, V3 *y)
{
	V3 ref = (fabsf(v3dot(z, up)) > 0.9f) ? fwd : up;
	*y = v3norm(v3sub(ref, v3mul(z, v3dot(ref, z))));
	*x = v3cross(z, *y);
}

/* upper arm / forearm stretched from a to b */
static void mdl_limb(const M4 *vp, int ch, int part, V3 a, V3 b, V3 up, V3 fwd, float thick, const float tint[4])
{
	V3 d = v3sub(b, a), x, y;
	float len = v3len(d);
	if (len < 0.02f) return;
	V3 z = v3mul(d, 1.0f / len);
	mdl_frame(z, up, fwd, &x, &y);
	mdl_part(vp, ch, part, a, v3mul(x, thick), v3mul(y, thick), v3mul(z, len), tint);
}

static void mdl_hand(const M4 *vp, int ch, int part, V3 at, V3 from, V3 up, V3 fwd, float k, const float tint[4])
{
	V3 z = v3norm(v3sub(at, from)), x, y;
	if (v3len(z) < 0.5f) z = fwd;
	mdl_frame(z, up, fwd, &x, &y);
	mdl_part(vp, ch, part, at, v3mul(x, k), v3mul(y, k), v3mul(z, k), tint);
}

static V3 mdl_body_pt(const Pose *pz, const float c[3], float k, float lift)
{
	return pose_pt(pz, c[0] * k, c[1] * k + lift, c[2] * k);
}

/* a ball in a shoulder / elbow, in the colour of the arm there, so no gap opens when the arm bends */
static void mdl_joint(const M4 *vp, int ch, int h, int j, V3 at, float k)
{
	const float *q = k_mdlJoint[ch][h][j];
	float t[4] = { q[1], q[2], q[3], 1.0f };
	if (g_mdlSkin > 0 && q[4] > 0.5f)
		for (int i = 0; i < 3; i++) t[i] = (float)k_furColors[g_mdlSkin % 6][i] / 255.0f;
	draw_sphere(vp, at, q[0] * k, g_mdlLod ? 2 : 1, T_WHITE, t);
}

/* the whole body.  overlay = false: the model itself.  true: see-through colour (monster, held, hurt, hands, blood) */
static void mdl_actor(const M4 *vp, int e, bool overlay)
{
	const Actor *a = &g_act[e];
	const bool self = (e == 0) && !g_mirror;
	const int ch = mdl_char(a);
	const bool own = (ch == 1 && MDL_HAS1) || (ch == 2 && MDL_HAS2);      /* has its own monster model: no red paint */
	const float k = mon_k(a), kb = self ? 1.0f : k;
	const float lift = 0.38f * (kb - 1.0f);                 /* a bigger monster must not stand in the floor */
	const int tier = self ? 0 : lod_at(a->pos, 0);
	Pose pz;
	actor_pose(a, e, &pz);
	g_mdlSkin = (ch == 2) ? 0 : a->skin;
	g_mdlLod = self ? 0 : mdl_lod_at(a->pos);
	g_mdlTalk = 0;
	if (self) {                                             /* lower / pull back your own body so it stays out of the camera */
		pz.org = v3add(pz.org, v3mul(pz.up, fminf(0.0f, -0.12f - k_mdlTop[ch])));
		pz.org = v3add(pz.org, v3mul(pz.f, fminf(0.0f, 0.08f - k_mdlFront[ch])));
	}
	const bool red = a->holder >= 0 || (a->monster && !own);
	const float rt[4] = { a->monster ? (a->mform ? 0.55f : 1.0f) : 0.85f, a->monster ? 0.10f : 0.0f,
	                      a->monster && a->mform ? 0.95f : 0.05f, a->monster ? 0.38f : 0.25f + 0.5f * a->tear };

	if (!overlay || red) {
		const float *t = overlay ? rt : k_white;
		const V3 r = v3mul(pz.r, pz.sc.x * kb), u = v3mul(pz.up, pz.sc.y * kb), f = v3mul(pz.f, pz.sc.z * kb);
		mdl_part(vp, ch, MP_CHEST, mdl_body_pt(&pz, k_mdlC[ch][MP_CHEST], kb, lift), r, u, f, t);
		mdl_part(vp, ch, MP_BELLY, mdl_body_pt(&pz, k_mdlC[ch][MP_BELLY], kb, lift), r, u, f, t);
	}
	if (!self) {                                            /* your own head would block the camera */
		const float pp = clampf(a->pitch, -0.6f, 0.6f), cp = cosf(pp), sp = sinf(pp);
		const V3 fh = v3add(v3mul(pz.f, cp), v3mul(pz.up, sp));
		const V3 uh = v3add(v3mul(pz.up, cp), v3mul(pz.f, -sp));
		const float mu = clampf(a->dmg / 1.6f, 0.0f, 1.0f);
		const V3 hsc = v3(pz.sc.x * (1.0f + 0.14f * mu), pz.sc.y * (1.0f - 0.22f * mu), pz.sc.z * (1.0f - 0.30f * mu));
		const V3 hc = mdl_body_pt(&pz, k_mdlC[ch][MP_HEAD], kb, lift);
		const V3 hx = v3mul(pz.r, hsc.x * kb), hy = v3mul(uh, hsc.y * kb), hz = v3mul(fh, hsc.z * kb);
		if (!overlay) {
			g_mdlTalk = (int)(clampf(a->talk, 0.0f, 1.0f) * (float)(MDL_LEVELS - 1) + 0.5f);
			mdl_part(vp, ch, MP_HEAD, hc, hx, hy, hz, k_white);
			if (a->hat || a->face)
				draw_cosmetics(vp, hc, pz.r, uh, fh, hsc, kb * k_mdlHeadH[ch] / 0.155f, tier, a->hat, a->face);
		} else {
			g_mdlTalk = (int)(clampf(a->talk, 0.0f, 1.0f) * (float)(MDL_LEVELS - 1) + 0.5f);
			if (red) mdl_part(vp, ch, MP_HEAD, hc, hx, hy, hz, rt);
			if (a->dmg > 0.01f) {                           /* bruised */
				const float bt[4] = { 0.55f, 0.08f, 0.20f, 0.30f + 0.55f * mu };
				mdl_part(vp, ch, MP_HEAD, hc, hx, hy, hz, bt);
			}
		}
	}
	for (int h = 0; h < 2; h++) {
		const V3 S = mdl_body_pt(&pz, k_mdlSh[ch][h], kb, lift);
		const V3 H = v3add(a->hand[h].H, pz.arm[h]);
		float thick;
		const V3 E = mdl_elbow(S, H, v3add(a->hand[h].elbow, pz.arm[h]), k_mdlArm[ch][h][0] * k, k_mdlArm[ch][h][1] * k, &thick);
		const float tk = k * thick;
		const int up = MP_UP0 + 3 * h, fore = MP_FORE0 + 3 * h, hand = MP_HAND0 + 3 * h;
		if (a->armOff[h]) {                                 /* ripped off: a bloody stump */
			static const float stump[4] = { 0.70f, 0.04f, 0.05f, 1.0f };
			if (!overlay && !self) draw_sphere(vp, S, 0.065f * k, 2, T_WHITE, stump);
			continue;
		}
		const float fist = (a->hand[h].grabbed ? 0.85f : 1.0f) * k;
		if (!overlay) {
			if (!self) mdl_joint(vp, ch, h, 0, S, tk);
			mdl_joint(vp, ch, h, 1, E, tk);
			mdl_limb(vp, ch, up, S, E, pz.up, pz.f, tk, k_white);
			mdl_limb(vp, ch, fore, E, H, pz.up, pz.f, tk, k_white);
			mdl_hand(vp, ch, hand, H, E, pz.up, pz.f, fist, k_white);
			if (h == 1 && has_hammer(a)) draw_hammer(vp, a, pz.arm[h]);
			continue;
		}
		if (a->gore > 0.0f) {
			const float bt[4] = { 0.50f, 0.02f, 0.03f, clampf(a->gore / 3.0f, 0.0f, 1.0f) * 0.75f };
			mdl_limb(vp, ch, fore, E, H, pz.up, pz.f, tk, bt);
			mdl_hand(vp, ch, hand, H, E, pz.up, pz.f, fist, bt);
		}
		int st = hand_vstate(a, e, h);
		if (st == 3 && own && a->hand[h].held < 0) st = 0;
		if (st) mdl_hand(vp, ch, hand, H, E, pz.up, pz.f, fist, k_state[st]);
	}
}

/* a torn-off piece of your model */
static void mdl_half(const M4 *vp, const Half *h, V3 r, V3 up, V3 f, float sc)
{
	static const float wound[4] = { 0.62f, 0.03f, 0.05f, 1.0f };
	static const float meat[4] = { 0.88f, 0.14f, 0.12f, 1.0f };
	const int ch = h->form;
	g_mdlSkin = (ch == 2) ? 0 : h->skin;
	g_mdlLod = mdl_lod_at(h->p);
	g_mdlTalk = 0;
	const V3 x = v3mul(r, sc), y = v3mul(up, sc), z = v3mul(f, sc);
	const float *cc = k_mdlC[ch][MP_CHEST], *cb = k_mdlC[ch][MP_BELLY], *chd = k_mdlC[ch][MP_HEAD];
	const float half = fmaxf(0.06f, 0.5f * (cc[1] - cb[1])) * sc;       /* half the height of one torso piece */
	V3 wc = h->p;
	if (h->kind == 0) {
		mdl_part(vp, ch, MP_CHEST, h->p, x, y, z, k_white);
		V3 hc = v3add(h->p, v3add(v3mul(x, chd[0] - cc[0]), v3add(v3mul(y, chd[1] - cc[1]), v3mul(z, chd[2] - cc[2]))));
		mdl_part(vp, ch, MP_HEAD, hc, x, y, z, k_white);
		wc = v3sub(h->p, v3mul(up, half));
	} else if (h->kind == 1) {
		mdl_part(vp, ch, MP_BELLY, h->p, x, y, z, k_white);
		wc = v3add(h->p, v3mul(up, half));
	} else if (h->kind == 2) {
		mdl_part(vp, ch, MP_HEAD, h->p, x, y, z, k_white);
		if (h->hat || h->face)
			draw_cosmetics(vp, h->p, r, up, f, v3(sc, sc, sc), k_mdlHeadH[ch] / 0.155f, 1, h->hat, h->face);
		wc = v3sub(h->p, v3mul(up, k_mdlHeadH[ch] * sc));
	} else {
		mdl_part(vp, ch, MP_CHEST, v3add(h->p, v3mul(up, half)), x, y, z, k_white);
		mdl_part(vp, ch, MP_BELLY, v3sub(h->p, v3mul(up, half)), x, y, z, k_white);
		wc = v3add(h->p, v3mul(up, 2.0f * half));
		for (int s = 0; s < 2; s++) {
			if ((h->armsOff >> s) & 1) continue;
			const float side = s ? 1.0f : -1.0f;
			V3 S = v3add(h->p, v3add(v3mul(r, k_mdlSh[ch][s][0] * sc), v3mul(up, half)));
			V3 E = v3add(S, v3mul(v3norm(v3add(v3mul(up, -1.0f), v3mul(r, 0.2f * side))), k_mdlArm[ch][s][0] * sc));
			V3 H = v3sub(E, v3mul(up, k_mdlArm[ch][s][1] * sc));
			mdl_limb(vp, ch, MP_UP0 + 3 * s, S, E, f, r, sc, k_white);
			mdl_limb(vp, ch, MP_FORE0 + 3 * s, E, H, f, r, sc, k_white);
			mdl_hand(vp, ch, MP_HAND0 + 3 * s, H, E, f, r, sc, k_white);
		}
	}
	draw_ell(vp, wc, r, up, f, 0.10f * sc, 0.03f * sc, 0.085f * sc, 2, T_WHITE, wound);
	draw_ell(vp, wc, r, up, f, 0.065f * sc, 0.04f * sc, 0.055f * sc, 2, T_WHITE, meat);
}

static void draw_actor(const M4 *vp, int e)
{
	const Actor *a = &g_act[e];
	if (!a->alive) return;
	if (MDL_ON) { mdl_actor(vp, e, false); return; }
	const bool self = (e == 0) && !g_mirror;
	const bool vf = a->mform != 0;             /* the Gilla Pass VOID GORILLA            */
	const int fur = vf ? T_VOID : T_FUR0 + a->skin;
	const float k = mon_k(a);                           /* the monster is bigger                */
	const float kb = self ? 1.0f : k;                   /* ... except for your own body          */
	const int tier = self ? 0 : lod_at(a->pos, 0);
	Pose pz;
	actor_pose(a, e, &pz);

	/* torso: chest + belly close up, a single egg shape further away */
	if (tier == 0) {
		draw_ellp(vp, &pz, 0.0f, -0.15f, 0.00f, 0.29f * kb, 0.19f * kb, 0.19f * kb, 1, fur, k_white);
		draw_ellp(vp, &pz, 0.0f, -0.28f, 0.03f, 0.23f * kb, 0.10f * kb, 0.20f * kb, 1, fur, k_white);
	} else {
		draw_ellp(vp, &pz, 0.0f, -0.19f, 0.01f, 0.28f * kb, 0.23f * kb, 0.20f * kb, 2, fur, k_white);
	}

	/* head, brow ridge, ears and the painted face */
	if (!self) {
		const float pp = clampf(a->pitch, -0.6f, 0.6f), cp = cosf(pp), sp = sinf(pp);
		const V3 fh = v3add(v3mul(pz.f, cp), v3mul(pz.up, sp));       /* the head looks up / down with the player */
		const V3 uh = v3add(v3mul(pz.up, cp), v3mul(pz.f, -sp));
		const float mu = clampf(a->dmg / 1.6f, 0.0f, 1.0f);                 /* hammer damage: the head gets squashed flat */
		const V3 hsc = v3(pz.sc.x * (1.0f + 0.14f * mu), pz.sc.y * (1.0f - 0.22f * mu), pz.sc.z * (1.0f - 0.30f * mu));
		g_headVoid = vf;
		draw_head(vp, pose_pt(&pz, 0.0f, 0.19f + 0.10f * (k - 1.0f), 0.09f), pz.r, uh, fh, hsc, k, tier, a->monster, fur, a->hat, a->face);
		{
			static const float eL[3] = { -0.050f, 0.016f, 0.155f }, eR[3] = { 0.050f, 0.016f, 0.155f }, mo[3] = { 0.0f, -0.068f, 0.188f };
			draw_talk(vp, pose_pt(&pz, 0.0f, 0.19f + 0.10f * (k - 1.0f), 0.09f), pz.r, uh, fh, hsc, k, a->talk, eL, eR, mo, 0.145f, 0.155f);
		}
		g_headVoid = false;
		if (vf) {                                                                 /* two curved horns */
			static const float horn[4] = { 0.16f, 0.10f, 0.22f, 1.0f };
			const V3 hc = pose_pt(&pz, 0.0f, 0.19f + 0.10f * (k - 1.0f), 0.09f);
			for (int sd = -1; sd <= 1; sd += 2) {
				const float fs = (float)sd;
				V3 b0 = v3add(hc, v3add(v3mul(pz.r, 0.09f * k * fs), v3mul(uh, 0.13f * k)));
				V3 b1 = v3add(b0, v3add(v3mul(pz.r, 0.07f * k * fs), v3mul(uh, 0.12f * k)));
				V3 b2 = v3add(b1, v3add(v3mul(pz.r, 0.02f * k * fs), v3mul(uh, 0.14f * k)));
				draw_limb_e(vp, b0, b1, 0.065f * k, 2, T_WHITE, horn);
				draw_limb_e(vp, b1, b2, 0.040f * k, 2, T_WHITE, horn);
			}
		}
	}

	/* arms and fists */
	for (int h = 0; h < 2; h++) {
		V3 S = v3add(shoulder_pos(a, h), pz.arm[h]), E = v3add(a->hand[h].elbow, pz.arm[h]), H = v3add(a->hand[h].H, pz.arm[h]);
		if (a->armOff[h]) {                                     /* ripped off: just a bloody stump at the shoulder */
			if (!self) {
				static const float stump[4] = { 0.70f, 0.04f, 0.05f, 1.0f };
				draw_sphere(vp, S, 0.088f * k, 2, fur, k_white);
				draw_sphere(vp, v3add(S, v3mul(pz.r, (h == 0 ? -0.06f : 0.06f) * k)), 0.065f * k, 2, T_WHITE, stump);
			}
			continue;
		}
		float fist = a->hand[h].grabbed ? 0.85f : 1.0f;
		if (tier == 0) {
			if (!self) draw_sphere(vp, S, 0.088f * k, 2, fur, k_white);                   /* shoulder */
			draw_limb_e(vp, S, E, 0.115f * k, lod_at(E, 1), fur, k_white);               /* upper arm */
			draw_limb_e(vp, E, H, 0.100f * k, lod_at(E, 1), fur, k_white);               /* forearm   */
			draw_sphere(vp, E, ELBOW_R * 1.15f * k, 2, fur, k_white);                     /* elbow     */
		} else {
			draw_limb(vp, S, E, 0.085f * k, fur, k_white);
			draw_limb(vp, E, H, 0.075f * k, fur, k_white);
		}
		draw_sphere(vp, H, HAND_R * 1.15f * fist * k, lod_at(H, self ? 0 : 1), fur, k_white);
		if (h == 1 && has_hammer(a)) draw_hammer(vp, a, pz.arm[h]);
	}
}

static void draw_actor_overlay(const M4 *vp, int e)
{
	const Actor *a = &g_act[e];
	if (!a->alive) return;
	if (MDL_ON) {                                           /* same shape as the model, so it needs "greater or equal" */
		C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_COLOR);
		mdl_actor(vp, e, true);
		C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_COLOR);
		return;
	}
	const bool self = (e == 0) && !g_mirror;
	const float k = mon_k(a);
	const float kb = self ? 1.0f : k;
	const int tier = self ? 0 : lod_at(a->pos, 0);
	Pose pz;
	actor_pose(a, e, &pz);
	if (a->monster || a->holder >= 0) {                     /* red shell round the body (and the head) */
		float al = a->monster ? 0.38f : 0.25f + 0.5f * a->tear;
		float tint[4] = { a->monster ? (a->mform ? 0.55f : 1.0f) : 0.85f, a->monster ? (a->mform ? 0.12f : 0.10f) : 0.0f, a->monster && a->mform ? 0.95f : 0.05f, al };
		draw_ellp(vp, &pz, 0.0f, -0.17f, 0.03f, 0.28f * kb * 1.07f, 0.25f * kb * 1.07f, 0.24f * kb * 1.07f, lod_at(a->pos, 1), T_WHITE, tint);
		if (!self)
			draw_ellp(vp, &pz, 0.0f, 0.19f + 0.10f * (k - 1.0f), 0.09f, 0.145f * k * 1.09f, 0.155f * k * 1.09f, 0.150f * k * 1.09f, lod_at(a->pos, 1), T_WHITE, tint);
	}
	if (a->dmg > 0.01f && !self) {                          /* a mushed face: swollen red-purple bruises and blood on the front of the head */
		const float mu = clampf(a->dmg / 1.6f, 0.0f, 1.0f);
		const float bt[4] = { 0.55f, 0.05f + 0.10f * (1.0f - mu), 0.20f, 0.35f + 0.50f * mu };
		const float hy = 0.19f + 0.10f * (k - 1.0f), hz = 0.09f + 0.10f * k;
		draw_ellp(vp, &pz, 0.0f, hy - 0.02f * k, hz, 0.10f * k, 0.09f * k, 0.05f * k, lod_at(a->pos, 1), T_WHITE, bt);
		for (int s = -1; s <= 1; s += 2)
			draw_ellp(vp, &pz, 0.05f * k * (float)s, hy + 0.035f * k, hz, 0.045f * k, 0.035f * k, 0.035f * k, 2, T_WHITE, bt);
	}
	const float hk = k;
	for (int h = 0; h < 2; h++) {
		V3 S = v3add(shoulder_pos(a, h), pz.arm[h]), E = v3add(a->hand[h].elbow, pz.arm[h]), H = v3add(a->hand[h].H, pz.arm[h]);
		if (a->armOff[h]) continue;
		if (a->gore > 0.0f) {                               /* blood on the hands and forearms after a rip */
			float bt[4] = { 0.50f, 0.02f, 0.03f, clampf(a->gore / 3.0f, 0.0f, 1.0f) * 0.75f };
			draw_sphere(vp, H, HAND_R * 1.15f * hk * 1.09f, lod_at(H, 1), T_WHITE, bt);
			if (tier < 2) draw_limb_e(vp, E, H, 0.100f * hk * 1.14f, lod_at(E, 1), T_WHITE, bt);
		}
		int st = hand_vstate(a, e, h);
		if (st == 0) continue;
		float fist = (st == 2) ? 0.85f : 1.0f;
		float tint[4] = { k_state[st][0], k_state[st][1], k_state[st][2], k_state[st][3] * 0.45f };
		draw_sphere(vp, H, HAND_R * 1.15f * fist * hk * 1.07f, lod_at(H, 1), T_WHITE, k_state[st]);
		if (tier == 0) {                                    /* arm shells: you, or anybody close by */
			draw_limb_e(vp, S, E, 0.115f * hk * 1.16f, lod_at(E, 1), T_WHITE, tint);
			draw_limb_e(vp, E, H, 0.100f * hk * 1.16f, lod_at(E, 1), T_WHITE, tint);
			draw_sphere(vp, E, ELBOW_R * hk * 1.15f * 1.12f, 2, T_WHITE, tint);
		}
	}
}

/* One half of a torn body: the upper half (head + chest) or the lower half (belly), each with a raw red cut. */
static void draw_half(const M4 *vp, const Half *h)
{
	float sc = clampf(h->life / 1.5f, 0.0f, 1.0f);
	if (sc <= 0.02f) return;
	const int fur = T_FUR0 + h->skin;
	V3 up = rot_axis(h->up, h->axis, h->ang), hint = rot_axis(h->hint, h->axis, h->ang);
	V3 r = v3cross(hint, up);
	if (v3len(r) < 0.1f) r = v3cross(v3(0, 0, 1), up);
	if (v3len(r) < 0.1f) r = v3(1, 0, 0);
	r = v3norm(r);
	V3 f = v3cross(up, r);
	if (MDL_ON) { mdl_half(vp, h, r, up, f, sc); return; }
	const int tier = lod_at(h->p, 0);
	static const float wound[4] = { 0.62f, 0.03f, 0.05f, 1.0f };
	static const float meat[4] = { 0.88f, 0.14f, 0.12f, 1.0f };
	static const float boneT[4] = { 0.93f, 0.89f, 0.78f, 1.0f };
	static const float gut[4] = { 0.82f, 0.38f, 0.42f, 1.0f };
	V3 sway = v3(sinf(g_time * 2.5f + h->ang) * 0.04f, 0.0f, cosf(g_time * 2.1f + h->ang) * 0.04f);
	if (h->kind == 0) {
		draw_ell(vp, h->p, r, up, f, 0.29f * sc, 0.19f * sc, 0.19f * sc, tier == 0 ? 1 : 2, fur, k_white);
		V3 wc = v3sub(h->p, v3mul(up, 0.175f * sc));
		draw_ell(vp, wc, r, up, f, 0.14f * sc, 0.035f * sc, 0.12f * sc, 2, T_WHITE, wound);                 /* raw edge */
		if (tier < 2) {
			draw_ell(vp, v3sub(wc, v3mul(up, 0.012f * sc)), r, up, f, 0.10f * sc, 0.03f * sc, 0.085f * sc, 2, T_WHITE, meat);   /* torn muscle */
			draw_ell(vp, v3sub(wc, v3mul(up, 0.022f * sc)), r, up, f, 0.028f * sc, 0.03f * sc, 0.028f * sc, 2, T_WHITE, boneT);  /* spine */
			V3 g1 = v3add(wc, v3add(v3(0, -0.14f * sc, 0), sway)), g2 = v3add(g1, v3add(v3(0, -0.13f * sc, 0), v3mul(sway, -0.8f)));
			draw_limb_e(vp, wc, g1, 0.07f * sc, 2, T_WHITE, gut);                                            /* something dangling */
			draw_limb_e(vp, g1, g2, 0.055f * sc, 2, T_WHITE, gut);
		}
		V3 hc = v3add(v3add(h->p, v3mul(up, 0.34f * sc)), v3mul(f, 0.09f * sc));
		draw_head(vp, hc, r, up, f, v3(sc, sc, sc), 1.0f, tier, false, fur, 0, 0);
	} else if (h->kind == 2) {                                   /* a head torn off at the neck */
		draw_head(vp, h->p, r, up, f, v3(sc, sc, sc), 1.0f, tier, false, fur, h->hat, h->face);
		V3 wc = v3sub(h->p, v3mul(up, 0.14f * sc));
		draw_ell(vp, wc, r, up, f, 0.10f * sc, 0.03f * sc, 0.09f * sc, 2, T_WHITE, wound);
		if (tier < 2) {
			draw_ell(vp, v3sub(wc, v3mul(up, 0.012f * sc)), r, up, f, 0.07f * sc, 0.03f * sc, 0.06f * sc, 2, T_WHITE, meat);
			draw_ell(vp, v3sub(wc, v3mul(up, 0.022f * sc)), r, up, f, 0.022f * sc, 0.03f * sc, 0.022f * sc, 2, T_WHITE, boneT);
			V3 g1 = v3add(wc, v3add(v3(0, -0.11f * sc, 0), sway));
			draw_limb_e(vp, wc, g1, 0.045f * sc, 2, T_WHITE, gut);
		}
	} else if (h->kind == 3) {                                   /* chest + belly with a torn neck (and the arms it still has) */
		const int bt = (tier == 0) ? 1 : 2;
		draw_ell(vp, v3add(h->p, v3mul(up, 0.065f * sc)), r, up, f, 0.29f * sc, 0.19f * sc, 0.19f * sc, bt, fur, k_white);
		draw_ell(vp, v3sub(h->p, v3mul(up, 0.065f * sc)), r, up, f, 0.23f * sc, 0.10f * sc, 0.20f * sc, bt, fur, k_white);
		V3 wc = v3add(h->p, v3mul(up, 0.245f * sc));
		draw_ell(vp, wc, r, up, f, 0.11f * sc, 0.035f * sc, 0.10f * sc, 2, T_WHITE, wound);
		if (tier < 2) {
			draw_ell(vp, v3add(wc, v3mul(up, 0.012f * sc)), r, up, f, 0.08f * sc, 0.03f * sc, 0.07f * sc, 2, T_WHITE, meat);
			draw_ell(vp, v3add(wc, v3mul(up, 0.05f * sc)), r, up, f, 0.022f * sc, 0.06f * sc, 0.022f * sc, 2, T_WHITE, boneT);
		}
		for (int s = 0; s < 2; s++) {
			if ((h->armsOff >> s) & 1) continue;
			V3 S = v3add(v3add(h->p, v3mul(up, 0.095f * sc)), v3mul(r, (s ? 0.24f : -0.24f) * sc));
			V3 E = v3add(S, v3add(v3mul(up, -0.28f * sc), v3add(v3mul(r, (s ? 0.06f : -0.06f) * sc), sway)));
			V3 H = v3add(E, v3add(v3mul(up, -0.26f * sc), v3mul(sway, -1.0f)));
			draw_limb_e(vp, S, E, 0.115f * sc, 2, fur, k_white);
			draw_limb_e(vp, E, H, 0.100f * sc, 2, fur, k_white);
			draw_sphere(vp, H, HAND_R * 1.15f * sc, 2, fur, k_white);
		}
	} else {
		draw_ell(vp, h->p, r, up, f, 0.25f * sc, 0.12f * sc, 0.22f * sc, tier == 0 ? 1 : 2, fur, k_white);
		V3 wc = v3add(h->p, v3mul(up, 0.105f * sc));
		draw_ell(vp, wc, r, up, f, 0.15f * sc, 0.035f * sc, 0.13f * sc, 2, T_WHITE, wound);
		if (tier < 2) {
			draw_ell(vp, v3add(wc, v3mul(up, 0.012f * sc)), r, up, f, 0.11f * sc, 0.03f * sc, 0.09f * sc, 2, T_WHITE, meat);
			draw_ell(vp, v3add(wc, v3mul(up, 0.022f * sc)), r, up, f, 0.028f * sc, 0.03f * sc, 0.028f * sc, 2, T_WHITE, boneT);
			V3 g1 = v3add(wc, v3add(v3(0, -0.14f * sc, 0), sway)), g2 = v3add(g1, v3add(v3(0, -0.15f * sc, 0), v3mul(sway, -0.8f)));
			draw_limb_e(vp, wc, g1, 0.08f * sc, 2, T_WHITE, gut);
			draw_limb_e(vp, g1, g2, 0.06f * sc, 2, T_WHITE, gut);
		}
	}
}

/* a football: a brown egg shape with two white stripes */
static void draw_ball(const M4 *vp, const Ball *b)
{
	if (b->kind == 1) {                                    /* a crate */
		static const float crate[4] = { 0.85f, 0.62f, 0.36f, 1.0f };
		M4 m = m4_basis(v3(0.38f, 0, 0), v3(0, 0.38f, 0), v3(0, 0, 0.38f), b->p);
		draw_cube(vp, &m, T_WOOD, crate);
		return;
	}
	if (b->kind == 2) {                                    /* a bouncy ball */
		static const float beach[4] = { 0.95f, 0.35f, 0.25f, 1.0f };
		draw_sphere(vp, b->p, 0.26f, lod_at(b->p, 0), T_WHITE, beach);
		return;
	}
	if (b->kind == 3) {                                    /* a barrel */
		static const float wood[4] = { 0.62f, 0.34f, 0.20f, 1.0f };
		static const float band[4] = { 0.20f, 0.20f, 0.24f, 1.0f };
		draw_limb_e(vp, v3sub(b->p, v3(0, 0.28f, 0)), v3add(b->p, v3(0, 0.28f, 0)), 0.42f, lod_at(b->p, 0), T_WOOD, wood);
		draw_limb(vp, v3add(b->p, v3(0, 0.12f, 0)), v3add(b->p, v3(0, 0.16f, 0)), 0.44f, T_WHITE, band);
		draw_limb(vp, v3sub(b->p, v3(0, 0.16f, 0)), v3sub(b->p, v3(0, 0.12f, 0)), 0.44f, T_WHITE, band);
		return;
	}
	static const float leather[4] = { 0.50f, 0.26f, 0.10f, 1.0f };
	static const float stripe[4] = { 0.95f, 0.93f, 0.88f, 1.0f };
	V3 ay = b->ax;
	V3 ax = v3cross(v3(0, 1, 0), ay);
	if (v3len(ax) < 0.1f) ax = v3(1, 0, 0);
	ax = v3norm(ax);
	V3 az = v3cross(ay, ax);
	draw_ell(vp, b->p, ax, ay, az, 0.115f, 0.195f, 0.115f, lod_at(b->p, 0), T_WHITE, leather);
	for (int s = -1; s <= 1; s += 2)
		draw_ell(vp, v3add(b->p, v3mul(ay, 0.075f * (float)s)), ax, ay, az, 0.110f, 0.010f, 0.110f, 2, T_WHITE, stripe);
}

static void draw_gib(const M4 *vp, const Gib *g)
{
	static const float tint[4] = { 1.0f, 0.55f, 0.55f, 1.0f };
	float sc = clampf(g->life / 1.5f, 0.0f, 1.0f);
	float ca = cosf(g->ang), sa = sinf(g->ang);
	V3 ax = v3(ca, 0.0f, sa), ay = v3(0.0f, 1.0f, 0.0f), az = v3(-sa, 0.0f, ca);
	float t = g->tone;
	if (g->shape == 2) {                                   /* chunk of meat: dark or bright red, a lumpy ellipsoid */
		float col[4] = { 0.55f + 0.30f * t, 0.03f + 0.05f * t, 0.04f, 1.0f };
		draw_ell(vp, g->p, ax, ay, az, g->r * sc * 1.3f, g->r * sc * 0.8f, g->r * sc, lod_at(g->p, 1), T_WHITE, col);
	} else if (g->shape == 4) {                            /* organ: dark purple-red and bigger */
		float col[4] = { 0.38f + 0.22f * t, 0.04f, 0.12f + 0.10f * t, 1.0f };
		draw_ell(vp, g->p, ax, ay, az, g->r * sc * 1.4f, g->r * sc * 0.9f, g->r * sc, lod_at(g->p, 1), T_WHITE, col);
	} else if (g->shape == 3) {                            /* bone shard: pale shaft with two knobs */
		static const float bone[4] = { 0.93f, 0.89f, 0.78f, 1.0f };
		V3 e = v3mul(ax, g->r * sc * 2.2f);
		draw_limb_e(vp, v3sub(g->p, e), v3add(g->p, e), g->r * sc * 0.9f, 2, T_WHITE, bone);
		draw_sphere(vp, v3add(g->p, e), g->r * sc * 0.75f, 2, T_WHITE, bone);
		draw_sphere(vp, v3sub(g->p, e), g->r * sc * 0.75f, 2, T_WHITE, bone);
	} else if (g->shape == 0) {
		draw_sphere(vp, g->p, g->r * sc, lod_at(g->p, 1), T_FUR0 + g->skin, tint);
	} else {                                               /* arm with a raw red stump */
		static const float stump[4] = { 0.70f, 0.04f, 0.05f, 1.0f };
		V3 e = v3(ca * 0.27f * sc, 0.0f, sa * 0.27f * sc);
		if (MDL_ON) {
			const int s0 = g->tone > 0.5f ? 1 : 0;
			const V3 u = v3(0, 1, 0), fw = v3(-sa, 0.0f, ca), dir = v3(ca * sc, 0.0f, sa * sc);
			const V3 S = v3sub(g->p, v3mul(dir, k_mdlArm[g->form][s0][0])), H = v3add(g->p, v3mul(dir, k_mdlArm[g->form][s0][1]));
			g_mdlSkin = (g->form == 2) ? 0 : g->skin;
			g_mdlLod = mdl_lod_at(g->p);
			mdl_limb(vp, g->form, MP_UP0 + 3 * s0, S, g->p, u, fw, sc, k_white);
			mdl_limb(vp, g->form, MP_FORE0 + 3 * s0, g->p, H, u, fw, sc, k_white);
			mdl_hand(vp, g->form, MP_HAND0 + 3 * s0, H, g->p, u, fw, sc, k_white);
			draw_sphere(vp, S, 0.06f * sc, 2, T_WHITE, stump);
			return;
		}
		draw_limb(vp, v3sub(g->p, e), v3add(g->p, e), 0.11f * sc, T_FUR0 + g->skin, tint);
		draw_sphere(vp, v3add(g->p, e), 0.07f * sc, 2, T_WHITE, stump);
	}
}

/* a flying drop of blood: a short streak along its direction */
static void draw_drop(const M4 *vp, const Drop *d)
{
	static const float red[4] = { 0.50f, 0.02f, 0.03f, 1.0f };
	if (!in_view(d->p, 0.3f)) return;
	float sp = v3len(d->v);
	V3 dir = (sp > 0.01f) ? v3mul(d->v, 1.0f / sp) : v3(0, -1, 0);
	float len = clampf(sp * 0.025f, 0.03f, 0.14f);
	draw_limb(vp, d->p, v3sub(d->p, v3mul(dir, len)), d->size * 1.6f, T_WHITE, red);
}

/* ---- floating names: every other player's name hangs above their head and always faces you ---- */
static void name_text3d(VBuf *b, const char *text, V3 c, float h, Col col)
{
	int n = (int)strlen(text);
	float cw = h * 0.75f, total = (float)n * cw;
	for (int i = 0; i < n; i++) {
		int cell = font_cell(text[i]);
		if (cell == 1) continue;
		if (b->n + 6 > b->cap) return;
		float u0 = (float)((cell % 8) * 8) / 64.0f, u1 = (float)((cell % 8) * 8 + 6) / 64.0f;
		float vt = 1.0f - (float)((cell / 8) * 8) / 64.0f, vb = 1.0f - (float)((cell / 8) * 8 + 8) / 64.0f;
		V3 l = v3add(c, v3mul(g_camRight, -0.5f * total + (float)i * cw));
		V3 r = v3add(l, v3mul(g_camRight, cw));
		V3 up = v3mul(g_camUp, 0.5f * h);
		Vertex q[4] = {
			{ l.x + up.x, l.y + up.y, l.z + up.z, u0, vt, col.r, col.g, col.b, col.a }, { r.x + up.x, r.y + up.y, r.z + up.z, u1, vt, col.r, col.g, col.b, col.a },
			{ r.x - up.x, r.y - up.y, r.z - up.z, u1, vb, col.r, col.g, col.b, col.a }, { l.x - up.x, l.y - up.y, l.z - up.z, u0, vb, col.r, col.g, col.b, col.a }
		};
		static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
		for (int k = 0; k < 6; k++) b->v[b->n++] = q[idx[k]];
	}
}

/* once per frame (after the GPU finished the last one): write the names into their part of the vertex buffer */
static void names_build(void)
{
	VBuf nb;
	vb_init(&nb, g_nameStart, NAME_VERTS);
	if (g_scene == SC_GAME && g_online) {
		for (int e = 1; e < NUM_ACTORS; e++) {
			const Actor *a = &g_act[e];
			if (!a->alive || !g_nr[e].used) continue;
			V3 top = v3add(a->pos, v3(0.0f, (a->monster ? 0.95f : 0.80f) + (MDL_ON ? 0.25f : 0.0f), 0.0f));
			float d = v3len(v3sub(top, g_camEye));
			if (d > 30.0f || !in_view(top, 1.0f)) continue;
			char nm[24];
			if (g_nr[e].name[0]) snprintf(nm, sizeof(nm), "%s", g_nr[e].name);
			else snprintf(nm, sizeof(nm), "PLAYER %d", g_nr[e].id + 1);
			float h = clampf(0.04f * d, 0.16f, 0.75f);
			V3 sh = v3add(v3mul(g_camRight, h * 0.07f), v3mul(g_camUp, -h * 0.07f));
			name_text3d(&nb, nm, v3add(top, sh), h, (Col){ 0.0f, 0.0f, 0.0f, 0.85f });          /* dark outline behind */
			name_text3d(&nb, nm, top, h, a->monster ? C_RED : (g_net.rel[g_nr[e].id & 7] == 3 ? C_GREEN : C_WHITE));   /* friends are green */
		}
	}
	g_nameN = nb.n;
	vb_flush(&nb, g_nameStart);
}

/* the start menu looks around the ground floor */
static void menu_camera(void)
{
	g_camEye = v3(cell_x(5.0f), 1.5f, cell_z(5.0f));
	g_camYaw = g_menuT * 0.20f;
	g_camPitch = 0.04f;
}

/* the shop: the camera swings round in front of your gorilla (and moves in if a wall is in the way) */
static void shop_camera(void)
{
	const Actor *me = &g_act[0];
	V3 look = v3add(me->pos, v3(0.0f, 0.20f, 0.0f));
	V3 dir = yaw_rot(v3(0, 0, 1), me->yaw + 1.2f * sinf(g_time * 0.7f));
	V3 eye = look;
	for (float dist = 1.5f; dist >= 0.55f; dist -= 0.15f) {
		eye = v3add(look, v3add(v3mul(dir, dist), v3(0.0f, 0.08f, 0.0f)));
		if (los(look, eye)) break;
	}
	resolve_sphere(&eye, 0.2f, NULL);
	V3 d = v3sub(look, eye);
	g_camEye = eye;
	g_camYaw = atan2f(-d.x, -d.z);
	g_camPitch = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z));
}

/* your camera, or (after you were ripped apart) a chase view of the monster */
static void update_camera(void)
{
	const Actor *me = &g_act[0];
	if (g_shopOpen && me->alive) { shop_camera(); return; }
	if (me->alive) {
		g_camEye = v3(me->pos.x, me->pos.y + EYE_UP, me->pos.z);
		g_camYaw = me->yaw;
		g_camPitch = me->pitch;
		g_specInit = false;
		return;
	}
	int tgt = -1;
	if (g_monster > 0 && g_act[g_monster].alive) tgt = g_monster;
	else for (int i = 1; i < NUM_ACTORS; i++) if (g_act[i].alive) { tgt = i; break; }
	V3 tp = (tgt >= 0) ? g_act[tgt].pos : me->pos;
	float tyaw = (tgt >= 0) ? g_act[tgt].yaw : me->yaw;
	V3 want = v3add(v3sub(tp, v3mul(yaw_rot(v3(0, 0, 1), tyaw), 2.8f)), v3(0, 1.4f, 0));
	if (!g_specInit) { g_specPos = want; g_specInit = true; }
	g_specPos = v3add(g_specPos, v3mul(v3sub(want, g_specPos), 0.06f));
	resolve_sphere(&g_specPos, 0.3f, NULL);
	V3 d = v3sub(v3add(tp, v3(0, 0.1f, 0)), g_specPos);
	g_camYaw = atan2f(-d.x, -d.z);
	g_camPitch = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z));
	g_camEye = g_specPos;
}

static void render_scene(void)
{
	V3 eye = g_camEye;
	if (g_shake > 0.0f) {                                           /* camera shake */
		float a = g_shake * 0.06f;
		eye = v3add(eye, v3(sinf(g_time * 47.0f) * a, sinf(g_time * 61.0f) * a, sinf(g_time * 53.0f) * a));
	}
	M4 view = make_view(eye, g_camYaw, g_camPitch);
	M4 vp = m4_mul(&g_proj, &view);

	/* static world, grouped by texture */
	for (int t = 0; t < NUM_TEX; t++)
		draw_range(&vp, t, g_texStart[g_zone][t], g_texCount[g_zone][t], k_white);
	draw_range(&vp, T_FONT, g_signStart[g_zone], g_signCount[g_zone], k_white);      /* wall signs (after the walls, they have see-through corners) */

	/* drop shadows under bodies and your hands (blended, no depth writes) */
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_COLOR);
	if (g_act[0].alive) for (int h = 0; h < 2; h++) if (!g_act[0].armOff[h]) draw_shadow(&vp, g_act[0].hand[h].H, 0.16f, 0.55f);
	if (g_quality < 2)
		for (int i = 0; i < NUM_ACTORS; i++)
			if (g_act[i].alive && v3len(v3sub(g_act[i].pos, g_camEye)) < 24.0f) draw_shadow(&vp, g_act[i].pos, 0.35f, 0.6f);
	for (int i = 0; i < NUM_BALLS; i++) if (ball_live(i)) draw_shadow(&vp, g_ball[i].p, 0.16f, 0.5f);
	for (int i = 0; i < MAX_DECALS; i++) if (g_decal[i].on) draw_blood(&vp, &g_decal[i], i);        /* blood on the floor and walls */
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);

	/* everybody (including you) + torn-apart pieces */
	for (int i = 0; i < NUM_ACTORS; i++)
		if (i == 0 || (v3len(v3sub(g_act[i].pos, g_camEye)) < 32.0f && in_view(g_act[i].pos, 1.7f))) draw_actor(&vp, i);
	for (int i = 0; i < MAX_GIBS; i++)
		if (g_gib[i].on && in_view(g_gib[i].p, 0.5f)) draw_gib(&vp, &g_gib[i]);
	if (g_quality < 2) for (int i = 0; i < MAX_DROPS; i++) if (g_drop[i].on) draw_drop(&vp, &g_drop[i]);
	for (int i = 0; i < MAX_HALVES; i++)
		if (g_half[i].on && in_view(g_half[i].p, 0.9f)) draw_half(&vp, &g_half[i]);
	for (int i = 0; i < NUM_BALLS; i++) if (ball_live(i) && in_view(g_ball[i].p, 0.4f)) draw_ball(&vp, &g_ball[i]);

	/* colour shells (blended over the fur) */
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_COLOR);
	for (int i = 0; i < NUM_ACTORS; i++)
		if (i == 0 || (v3len(v3sub(g_act[i].pos, g_camEye)) < 32.0f && in_view(g_act[i].pos, 1.7f))) draw_actor_overlay(&vp, i);

	draw_range(&vp, T_FONT, g_nameStart, g_nameN, k_white);                             /* floating player names */

	/* screen-edge vignettes (no depth test) */
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	draw_vignette(g_slap * 0.85f, 1.0f, 0.93f, 0.85f, g_fovCur);                       /* hard slap       */
	draw_vignette(g_hurt * 0.95f, 0.80f, 0.02f, 0.02f, g_fovCur);                      /* torn apart      */
	draw_vignette(g_splat * 0.80f, 0.60f, 0.0f, 0.02f, g_fovCur);                      /* blood on the lens */
	if (g_act[0].monster && g_act[0].alive)                                              /* you are monster */
		draw_vignette(0.22f + 0.08f * sinf(g_time * 3.0f), 0.75f, 0.08f, 0.05f, g_fovCur);

	/* flat text HUD on the screen plane */
	draw_layer(&g_proj, STEREO_FOCAL, g_fovCur, 400.0f, 240.0f, g_hudStart, g_hudB.n);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
}

static void render_eye(C3D_RenderTarget *target, float iod)
{
	C3D_RenderTargetClear(target, C3D_CLEAR_ALL, SKY_COLOR, 0);
	C3D_FrameDrawOn(target);
	C3D_Mtx p;
	Mtx_PerspStereoTilt(&p, C3D_AngleFromDegrees(g_fovCur), C3D_AspectRatioTop, 0.05f, 300.0f,
	                    iod, STEREO_FOCAL, false);
	g_proj = m4_from_c3d(&p);
	render_scene();
}

static void render_bottom(C3D_RenderTarget *target)
{
	C3D_RenderTargetClear(target, C3D_CLEAR_ALL, UI_BG_COLOR, 0);
	C3D_FrameDrawOn(target);
	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	C3D_Mtx p;
	Mtx_PerspTilt(&p, C3D_AngleFromDegrees(90.0f), 320.0f / 240.0f, 0.1f, 10.0f, false);
	M4 proj = m4_from_c3d(&p);
	draw_layer(&proj, 1.0f, 90.0f, 320.0f, 240.0f, g_uiStart, g_uiB.n);
	C3D_DepthTest(true, GPU_GREATER, GPU_WRITE_ALL);
}

static void update_fov(void)
{
	float target = 75.0f;
	if (g_set.fovMode == FOV_WIDE) target = 95.0f;
	else if (g_set.fovMode == FOV_DYNAMIC) target = 75.0f + 25.0f * clampf((v3len(g_act[0].vel) - 4.0f) / 10.0f, 0.0f, 1.0f);
	g_fovCur += (target - g_fovCur) * 0.12f;
}

/* ---------------------------------------------------------------------------
 *  main
 * ------------------------------------------------------------------------- */
int main(int argc, char **argv)
{
	(void)argc; (void)argv;
	gfxInitDefault();
	gfxSet3D(true);
	C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
	{                                           /* old or new 3DS? (unknown = assume new) */
		bool isNew = true;
		if (R_SUCCEEDED(APT_CheckNew3DS(&isNew))) g_hwOld = !isNew;
	}
	/* New 3DS: homebrew starts on the OLD 3DS speed (268 MHz).  This switches on the full 804 MHz CPU + L2 cache. */
	if (!g_hwOld) osSetSpeedupEnable(true);
	apply_console_mode();
#ifdef HAVE_IRRST
	if (!g_hwOld) { irrstInit(); g_irrstOn = true; }     /* the C-Stick / ZL / ZR service only exists on a New 3DS */
#endif
	HIDUSER_EnableGyroscope();

	C3D_RenderTarget *topL = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
	C3D_RenderTarget *topR = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
	C3D_RenderTarget *bot  = C3D_RenderTargetCreate(240, 320, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
	C3D_RenderTargetSetOutput(topL, GFX_TOP, GFX_LEFT,  DISPLAY_TRANSFER_FLAGS);
	C3D_RenderTargetSetOutput(topR, GFX_TOP, GFX_RIGHT, DISPLAY_TRANSFER_FLAGS);
	C3D_RenderTargetSetOutput(bot, GFX_BOTTOM, GFX_LEFT, DISPLAY_TRANSFER_FLAGS);

	/* shader */
	DVLB_s *vsh_dvlb = DVLB_ParseFile((u32 *)vshader_shbin, vshader_shbin_size);
	shaderProgram_s program;
	shaderProgramInit(&program);
	shaderProgramSetVsh(&program, &vsh_dvlb->DVLE[0]);
	C3D_BindProgram(&program);
	uLoc_mvp  = shaderInstanceGetUniformLocation(program.vertexShader, "mvp");
	uLoc_tint = shaderInstanceGetUniformLocation(program.vertexShader, "tint");

	/* vertex layout: position(3f) texcoord(2f) color(4f) */
	C3D_AttrInfo *attr = C3D_GetAttrInfo();
	AttrInfo_Init(attr);
	AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
	AttrInfo_AddLoader(attr, 1, GPU_FLOAT, 2);
	AttrInfo_AddLoader(attr, 2, GPU_FLOAT, 4);

	build_level();
	build_nav();
	bool ok = build_textures() && build_geometry();

	if (ok) {
		C3D_BufInfo *buf = C3D_GetBufInfo();
		BufInfo_Init(buf);
		BufInfo_Add(buf, g_vbo, sizeof(Vertex), 3, 0x210);

		/* texture * vertex colour (colour = baked shading * tint) */
		C3D_TexEnv *env = C3D_GetTexEnv(0);
		C3D_TexEnvInit(env);
		C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0);
		C3D_TexEnvFunc(env, C3D_Both, GPU_MODULATE);

		C3D_CullFace(GPU_CULL_NONE);
		C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA,
		               GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA);

		load_game();
		wallet_load();
		pass_load();
		apply_console_mode();
		srand((unsigned)osGetTime());
		sfx_init();                                /* build the sound effects */
		server_load();                             /* remembered server name (online) */
		name_load();                               /* remembered player name */
		dev_id_load();                             /* which console this is (for unique names) */
		net_reset();
		g_scene = SC_MENU;                         /* the ONLINE / OFFLINE menu is only the fallback */
		if (g_serverHost[0]) menu_begin_online();   /* straight into the online hangout */
	} else {
		consoleInit(GFX_BOTTOM, NULL);
		printf("Init failed (texture/vertex memory).\nPress START to exit.\n");
	}

	u64 lastTick = svcGetSystemTick();
	while (aptMainLoop()) {
		/* how long did the last frame really take?  A slow frame runs the game twice instead of in slow motion */
		u64 nowTick = svcGetSystemTick();
		float realDt = (float)(nowTick - lastTick) / (float)SYSCLOCK_ARM11;
		lastTick = nowTick;
		int steps = clampi((int)(realDt / DT + 0.5f), 1, 2);
		if (realDt > 0.0005f) g_fps += (clampf(1.0f / realDt, 1.0f, 120.0f) - g_fps) * 0.08f;
		if (realDt > DT * 1.4f && realDt < 0.5f) g_slowFrames += 2; else if (g_slowFrames > 0) g_slowFrames--;
		if (g_slowFrames >= 24 && g_quality < 2) { g_quality++; g_slowFrames = 0; }     /* keep missing 60 fps: draw less */

		hidScanInput();
		u32 down = hidKeysDown();
		u32 held = hidKeysHeld();
#ifdef HAVE_IRRST
		if (g_irrstOn) {
			irrstScanInput();
			held |= irrstKeysHeld();
		}
#endif
		if (down & KEY_START) {
			if (ok && g_scene == SC_GAME) {            /* START in a game = pause menu (START again = resume) */
				if (g_shopOpen) g_shopOpen = false; else g_paused = !g_paused;      /* START closes the shop first */
				grab_clear();
				g_infoOpen = false;
				g_passOpen = false;
				g_friendsOpen = false;
				g_pauseSel = 0;
				g_touchOwner = 0;
			} else {
				break;                                 /* START in the menus = exit the app */
			}
		}
		if (!ok) { gspWaitForVBlank(); continue; }

		/* look: gyro + D-Pad (the gyro keeps running in the menus so it is warmed up when the game starts) */
		angularRate gr;
		hidGyroRead(&gr);
		float raw[3] = { (float)gr.x, (float)gr.y, (float)gr.z };
		float dyaw, dpitch;
		process_gyro(raw, &dyaw, &dpitch);

		if (g_upOpen) {
			up_frame(down);
		} else if (g_scene == SC_GAME) {
			if (g_shopOpen && !(g_online && g_zone == 1)) g_shopOpen = false;      /* the shop only exists in the hangout */
			const bool menuWas = g_paused || g_shopOpen;      /* a button that was pressed inside a menu must not also reach the game */
			if (g_paused) pause_frame(down); else if (g_shopOpen) shop_frame(down);           /* the pause menu: resume / net info / main menu / quit */
			if (g_quit) break;
			if (g_scene == SC_GAME) {                  /* (not if we just went back to the main menu) */
				GameInput in;
				float dpadYaw = 0.0f, dpadPitch = 0.0f;
				if (g_paused || g_shopOpen) {                        /* paused: you stand still, nothing you press reaches the game */
					memset(&in, 0, sizeof(in));
					dyaw = 0.0f;
					dpitch = 0.0f;
					g_stickYaw = 0.0f;
					g_stickPitch = 0.0f;
				} else {
					read_input(&in, &dpadYaw, &dpadPitch, menuWas ? (down & ~(u32)(KEY_A | KEY_B | KEY_Y)) : down, held);
				}
				if (g_online) net_pump();              /* what the server told us since last frame */
				if (!(g_paused || g_shopOpen) || g_online)             /* offline the whole world stops; online it has to keep going */
					for (int st = 0; st < steps; st++) /* snap-turns only happen once, smooth turning every step */
						update_game(&in, dyaw + g_stickYaw + ((st == 0 || g_set.dpadMode == DPAD_SMOOTH) ? dpadYaw : 0.0f), dpitch + dpadPitch + g_stickPitch);
				if (g_online) { net_frame(clampf(realDt, 0.0f, 0.1f)); online_watch(); }
			}
		} else if (g_infoOpen) {
			info_frame(down);
		} else {
			menu_frame(down);
		}
		if (g_quit) break;

		sfx_stretch_apply(g_scene == SC_GAME && !(g_paused && !g_online));      /* rubber squeak follows the stretch (silent in menus / offline pause) */
		if (g_vc.on && !(g_online && g_scene == SC_GAME)) voice_stop();      /* left the online game: microphone + speakers off */

		/* settings auto-save (debounced so rapid taps make one write) */
		if (g_saveDirty && --g_saveDelay <= 0) save_game();
		if (g_walDirty && --g_walDelay <= 0) wallet_save();          /* coins / cosmetics */
		if (g_passDirty && --g_passDelay <= 0) pass_save();          /* Gilla Pass xp / rewards */

		g_mirror = (g_scene == SC_GAME && g_shopOpen);
		if (g_scene == SC_GAME) cos_self_apply();
		if (g_scene == SC_GAME) update_camera(); else menu_camera();
		update_fov();
		update_view();
		float iod = osGet3DSliderState() * STEREO_IOD_MAX;

		C3D_FrameBegin(C3D_FRAME_SYNCDRAW);        /* locks to the 60 Hz refresh */
		if (g_upOpen)                { up_hud_build(); up_ui_build(); }
		else if (g_infoOpen)         { info_hud_build(); info_ui_build(); }
		else if (g_passOpen && g_scene == SC_GAME) { pass_hud_build(); pass_ui_build(); }      /* NETWORK INFO, on top of everything */
		else if (g_scene == SC_GAME) { hud_build(); if (g_paused) pause_ui_build(); else if (g_shopOpen) shop_ui_build(); else ui_build(); }   /* dynamic text, written after the GPU finished the last frame */
		else                         { menu_hud_build(); menu_ui_build(); }
		names_build();
		render_eye(topL, -iod);
		if (iod > 0.0f) render_eye(topR, iod);
		render_bottom(bot);
		C3D_FrameEnd(0);
	}

	if (g_saveDirty) save_game();
	if (g_walDirty) wallet_save();
	if (g_passDirty) pass_save();
	for (int i = 0; i < 150 && g_up.threads > 0; i++) svcSleepThread(10000000LL);   /* let a running update finish */
	nt_shutdown();
	voice_stop();
	sfx_shutdown();
	HIDUSER_DisableGyroscope();
#ifdef HAVE_IRRST
	if (g_irrstOn) irrstExit();
#endif
	for (int i = 0; i < NUM_TEX; i++) C3D_TexDelete(&g_tex[i]);
	if (g_vbo) linearFree(g_vbo);
	shaderProgramFree(&program);
	DVLB_Free(vsh_dvlb);
	C3D_Fini();
	gfxExit();
	return 0;
}
