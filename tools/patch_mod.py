#!/usr/bin/env python3
"""The mod menu, game side.  GitHub runs this before the build."""
import os, re, sys

PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source", "main.c")
src = open(PATH, encoding="utf-8").read()

def loose(s):
    return r"\s*".join(re.escape(w) for w in re.findall(r"\w+|[^\w\s]", s))

def patch(find, before="", after="", replace=None):
    global src
    src, n = re.subn(loose(find), lambda m: before + (m.group(0) if replace is None else replace) + after, src, count=1)
    if n != 1:
        sys.exit("PATCH ERROR: could not find: " + find)

GLOBALS = r'''
/* ---- mod menu ---- */
enum { MOD_FLY = 1, MOD_NOCLIP = 2, MOD_SPEED = 4, MOD_JUMP = 8, MOD_GOD = 16, MOD_MONSTER = 32 };
static bool g_isMod = false, g_modOpen = false;
static int  g_modFlags = 0, g_modSel = 0, g_godMask = 0;
static bool mod_on(int f) { return g_online && g_isMod && (g_modFlags & f) != 0; }
static int  net_id_of_slot(int s);
static bool is_god(int slot) { int id = net_id_of_slot(slot); return g_online && id < 8 && ((g_godMask >> id) & 1); }
'''

MENU = r'''#define MOD_ROWS 8
static void mod_frame(u32 down)
{
	static const int bit[6] = { MOD_FLY, MOD_NOCLIP, MOD_SPEED, MOD_JUMP, MOD_GOD, MOD_MONSTER };
	touchPosition tp;
	tp.px = 0; tp.py = 0;
	bool tap = (down & KEY_TOUCH) != 0;
	if (tap) hidTouchRead(&tp);
	int pick = -1;
	if (down & KEY_B) { g_modOpen = false; return; }
	if (down & KEY_DUP)   g_modSel = (g_modSel + MOD_ROWS - 1) % MOD_ROWS;
	if (down & KEY_DDOWN) g_modSel = (g_modSel + 1) % MOD_ROWS;
	if (down & KEY_A) pick = g_modSel;
	if (tap) for (int i = 0; i < MOD_ROWS; i++) if (hit(tp.px, tp.py, 20, 40 + 24 * i, 280, 22)) { pick = i; g_modSel = i; }
	if (pick < 0) return;
	if (pick == 7) { g_modOpen = false; return; }
	if (pick == 6) g_modFlags = 0; else g_modFlags ^= bit[pick];
	u8 m[2] = { 'Z', (u8)g_modFlags };
	nt_send_event(m, 2);
}

static void mod_ui_build(VBuf *b)
{
	static const char *lab[MOD_ROWS] = { "FLY", "NOCLIP", "SPEED", "SUPER JUMP", "GOD MODE", "ALWAYS MONSTER", "ALL OFF", "BACK" };
	vb_rect(b, 0, 0, 320, 34, C_HDR);
	vb_rect(b, 0, 34, 320, 2, C_PANEL2);
	vb_text(b, 8, 10, 2, "MOD MENU", C_YELLOW);
	vb_text(b, 130, 14, 1, "FLY: CIRCLE PAD, HOLD X = UP", C_CREAM);
	for (int i = 0; i < MOD_ROWS; i++) {
		char t[32];
		if (i < 6) snprintf(t, sizeof(t), "%s: %s", lab[i], (g_modFlags & (1 << i)) ? "ON" : "OFF");
		else snprintf(t, sizeof(t), "%s", lab[i]);
		menu_btn(b, 20, (float)(40 + 24 * i), 280, 22, t, 2, i == g_modSel);
	}
}

'''

FLY = r'''if (e == 0 && mod_on(MOD_FLY | MOD_NOCLIP) && a->holder < 0) {          /* mod: fly */
		circlePosition cp = { 0, 0 };
		u32 keys = 0;
		if (!g_paused) { hidCircleRead(&cp); keys = hidKeysHeld(); }
		float sx = clampf((float)cp.dx / CPAD_FULL, -1.0f, 1.0f), sz = clampf((float)cp.dy / CPAD_FULL, -1.0f, 1.0f);
		if (fabsf(sx) < 0.15f) sx = 0.0f;
		if (fabsf(sz) < 0.15f) sz = 0.0f;
		V3 fw = v3(-sinf(a->yaw) * cosf(a->pitch), sinf(a->pitch), -cosf(a->yaw) * cosf(a->pitch));
		V3 want = v3add(v3mul(fw, sz), v3(cosf(a->yaw) * sx, (keys & KEY_X) ? 1.0f : 0.0f, -sinf(a->yaw) * sx));
		a->vel = v3mul(want, mod_on(MOD_SPEED) ? 12.0f : 6.0f);
		for (int h = 0; h < 2; h++) { a->hand[h].launch = v3(0, 0, 0); a->hand[h].grabbed = false; }
		a->fly = 0.0f;
		a->pos = v3add(a->pos, v3mul(a->vel, dt));
		if (mod_on(MOD_NOCLIP)) a->ground = false; else body_collide(a, false);
	} else '''

CASE = '''case 'O':                                          /* mod news */
		if (len >= 3) { g_isMod = m[1] != 0; g_godMask = m[2]; if (!g_isMod) { g_modFlags = 0; g_modOpen = false; } }
		break;
	'''

patch("static bool g_online = false;", after=GLOBALS)
patch("g_net.round = -1;", after="\n\tg_isMod = false; g_modOpen = false; g_modFlags = 0; g_godMask = 0;")
patch("case 'F': g_net.full = true;", before=CASE)
patch("float wspd = a->monster ? WALK_MONSTER_SPEED : WALK_RUN_SPEED;", after="\n\t\tif (e == 0 && mod_on(MOD_SPEED)) wspd *= 2.5f;")
patch("v = v3mul(acc, 1.0f / (float)nEng);", after="\n\t\t\t\tif (e == 0 && mod_on(MOD_SPEED)) v = v3mul(v, 1.8f);")
patch("a->vel.y = JUMP_SPEED;", after="\n\t\tif (e == 0 && mod_on(MOD_JUMP)) a->vel.y *= 2.3f;")
patch("if (a->holder >= 0) { /* being held: the holder moves us */", before=FLY)
patch("if (i == e || !v->alive || v->monster) continue;", after="\n\t\t\t\tif (is_god(i)) continue;")
patch("if (!v->alive || v->monster || v->holder == e) continue;", after="\n\t\tif (is_god(i)) continue;")
patch("static int pause_items(int *ids)", before=MENU)
patch("if (g_passOpen) { pass_frame(down); return; }", before="if (g_modOpen) { mod_frame(down); return; }\n\t")
patch("int pick = -1; if (g_pauseSel >= n) g_pauseSel = 0;",
      after="\n\tif (g_online && g_isMod && ((down & KEY_X) || (tap && hit(tp.px, tp.py, 214, 4, 102, 28)))) { g_modOpen = true; g_modSel = 0; return; }")
patch("if (g_friendsOpen) { friends_ui_build(b);", before="if (g_modOpen) { mod_ui_build(b); vb_flush(b, g_uiStart); return; }\n\t")
patch('vb_text(b, 120, 14, 1, g_online ? "ONLINE: THE GAME KEEPS RUNNING" : "OFFLINE: THE GAME IS STOPPED", C_CREAM);',
      replace='if (g_online && g_isMod) menu_btn(b, 216, 6, 96, 22, "MOD (X)", 1, false);\n\telse vb_text(b, 120, 14, 1, g_online ? "ONLINE: THE GAME KEEPS RUNNING" : "OFFLINE: THE GAME IS STOPPED", C_CREAM);')
patch("g_friendsOpen = false; g_pauseSel = 0;", before="g_modOpen = false;\n\t\t\t\t")
open(PATH, "w", encoding="utf-8").write(src)
print("mod menu patched")
