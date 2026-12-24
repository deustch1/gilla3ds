#!/usr/bin/env python3
"""Owner-only button in the pause menu: unlock the VOID GORILLA.  GitHub runs this on source/main.c before building."""
import os, sys

OWNER = "REVVZ2"
path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source", "main.c")
src = open(path, encoding="utf-8", newline="").read().replace("\r\n", "\n")

def swap(old, new):
    global src
    if src.count(old) != 1:
        sys.exit("PATCH ERROR: expected exactly one of: " + old)
    src = src.replace(old, new)

HELPERS = r'''/* owner only: online, and the server has confirmed the username */
static bool is_owner(void)
{
	char key[16];
	int n = 0;
	for (const char *p = g_playerName; *p && n < 15; p++)
		if (isalnum((unsigned char)*p)) key[n++] = *p;
	key[n] = 0;
	return g_online && g_net.nameDone && strcmp(key, "@OWNER@") == 0;
}

static void unlock_void(void)
{
	for (int t = 0; t < PASS_TIERS; t++)
		if (k_passRw[t].type == PR_FORM) g_pass.claimed |= 1u << t;
	g_pass.formOn = 1;
	g_passDirty = true;
	g_passDelay = 30;
}

'''.replace("@OWNER@", OWNER)

if "unlock_void" not in src:
    swap("static int pause_items(int *ids)", HELPERS + "static int pause_items(int *ids)")

    swap("int n = pause_items(ids);\n\tint pick = -1;",
         "int n = pause_items(ids);\n\tint pick = -1;\n"
         "\tif (is_owner() && ((down & KEY_X) || (tap && hit(tp.px, tp.py, 216, 6, 96, 22)))) { unlock_void(); return; }")

    swap('vb_text(b, 120, 14, 1, g_online ? "ONLINE: THE GAME KEEPS RUNNING" : "OFFLINE: THE GAME IS STOPPED", C_CREAM);',
         'if (is_owner()) menu_btn(b, 216, 6, 96, 22, pass_has_form() ? "VOID UNLOCKED" : "UNLOCK VOID (X)", 1, false);\n'
         '\telse vb_text(b, 120, 14, 1, g_online ? "ONLINE: THE GAME KEEPS RUNNING" : "OFFLINE: THE GAME IS STOPPED", C_CREAM);')

    open(path, "w", encoding="utf-8", newline="\n").write(src)

print("void unlock button added")
