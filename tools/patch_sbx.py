#!/usr/bin/env python3
"""Sandbox on the backrooms or the school, your choice.  GitHub runs this before the build."""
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

SPAWN = r'''static V3 sandbox_spawn(int id)
{
	float i = (float)(((id % 6) + 6) % 6);
	if (g_sbxMap == 2) return v3(-1.0f + 0.4f * i, 0.9f, 5.0f);
	return v3(cell_x(3.0f + 0.8f * i), 0.9f, cell_z(5.0f));
}'''

SAME = r'''
/* is that player in the same sandbox map as me? */
static bool same_map(int id) { return g_zone != 3 || (((g_schoolMask >> (id & 7)) & 1) != 0) == (g_sbxMap == 2); }
'''

BUTTONS = r'''static void menu_btn(VBuf *b, float x, float y, float w, float h, const char *label, int scale, bool hot);
static bool sbx_door(void)
{
	const Actor *me = &g_act[0];
	float dx = me->pos.x - SBX_PX, dz = me->pos.z - SBX_PZ;
	return !g_hideUI && g_online && g_zone == 1 && g_scene == SC_GAME && !g_paused && !g_shopOpen && me->alive
	       && dx * dx + dz * dz < SBX_RADIUS * SBX_RADIUS && me->pos.y < 3.0f;
}

static bool sbx_pick(int px, int py)          /* touch: join a sandbox map, or leave it */
{
	if (sbx_door() && py >= 180 && py < 210) {
		g_sbxMap = (px < 160) ? 0 : 2;
		sandbox_go(true);
		return true;
	}
	if (sbx_on() && px >= 6 && px < 86 && py >= 164 && py < 186) {
		sandbox_go(false);
		return true;
	}
	return false;
}

static void sbx_pick_draw(VBuf *b)
{
	if (sbx_door()) {
		vb_text(b, 6, 168, 1, "SANDBOX: PICK A MAP", C_YELLOW);
		menu_btn(b, 8, 180, 148, 28, "BACKROOMS", 2, false);
		menu_btn(b, 164, 180, 148, 28, "SCHOOL", 2, false);
	}
	if (sbx_on()) menu_btn(b, 8, 164, 76, 20, "LEAVE", 1, false);
}

'''

CASE = '''case 'Q':                                          /* who is in the school sandbox */
		if (len >= 2) g_schoolMask = m[1];
		break;
	'''

patch("static V3 sandbox_spawn(int id) { return v3(-3.0f + 1.2f * (float)(((id % 6) + 6) % 6), 0.9f, 8.0f); }", replace=SPAWN)
patch("static int g_zone = 0;",
      replace="static int g_sbxMap = 0, g_schoolMask = 0;   /* sandbox map: 0 = backrooms, 2 = school */\nstatic int g_zone = 0;",
      after=SAME)
patch("const int z = g_zone;", replace="const int z = g_zone == 3 ? g_sbxMap : g_zone;")
patch("draw_range(&vp, t, g_texStart[g_zone][t], g_texCount[g_zone][t], k_white);",
      replace="draw_range(&vp, t, g_texStart[g_zone == 3 ? g_sbxMap : g_zone][t], g_texCount[g_zone == 3 ? g_sbxMap : g_zone][t], k_white);")
patch("draw_range(&vp, T_FONT, g_signStart[g_zone], g_signCount[g_zone], k_white);",
      replace="draw_range(&vp, T_FONT, g_signStart[g_zone == 3 ? g_sbxMap : g_zone], g_signCount[g_zone == 3 ? g_sbxMap : g_zone], k_white);")
patch("if (g_nr[slot].sand != (g_zone == 3))", replace="if (g_nr[slot].sand != (g_zone == 3) || !same_map(g_nr[slot].id))")
patch("bool want = (g_nr[e].sand == (g_zone == 3))", after=" && same_map(id)")
patch("if (id >= NUM_BALLS || sender == g_net.myId) return;", after="\n\tif (!same_map(sender)) return;")
patch("u8 sm[2] = { 'S', (u8)(in ? 1 : 0) };", replace="u8 sm[2] = { 'S', (u8)(in ? (g_sbxMap == 2 ? 2 : 1) : 0) };")
patch("if ((g_zone == 1 || g_zone == 3) && g_act[0].alive) {", replace="if (g_zone == 1 && g_act[0].alive) {")
patch("if (inside && !was) sandbox_go(g_zone == 1);", replace="(void)was;")
patch("g_net.round = -1;", after="\n\tg_schoolMask = 0;")
patch("case 'F': g_net.full = true;", before=CASE)
m = re.search(loose("static void sbx_press(int i)"), src)
if not m:
    sys.exit("PATCH ERROR: could not find the sandbox buttons")
src = src[:m.start()] + BUTTONS + src[m.start():]
patch("else if (sbx_hit(px, py) >= 0)", before="else if (sbx_pick(px, py)) g_touchOwner = 2;\n\t\t")
patch("if (ripstrip_on()) {", before="sbx_pick_draw(b);\n\t")
open(PATH, "w", encoding="utf-8").write(src)
print("sandbox maps patched")
