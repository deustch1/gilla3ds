#!/usr/bin/env python3
"""Banning, game side: shows the ban and can block OFFLINE.  GitHub runs this before the build."""
import os, re, sys

PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source", "main.c")
src = open(PATH, encoding="utf-8").read()

def loose(s):
    return r"\s*".join(re.escape(w) for w in re.findall(r"\w+|[^\w\s]", s))

def patch(find, make, what):
    global src
    src, n = re.subn(loose(find), make, src, count=1)
    if n != 1:
        sys.exit("PATCH ERROR: could not find " + what)

CODE = r'''/* ---- bans: remembered on the SD card ---- */
#define BAN_PATH  "sdmc:/gt3ds_ban.bin"
#define BAN_MAGIC 0x314E4142u
static struct { u32 magic, offline; u64 until; } g_ban;
static bool g_banRead = false;

static u64 ban_secs(void)                 /* seconds left, 0 = not banned */
{
	if (!g_banRead) {
		g_banRead = true;
		FILE *f = fopen(BAN_PATH, "rb");
		if (f) {
			if (fread(&g_ban, sizeof(g_ban), 1, f) != 1 || g_ban.magic != BAN_MAGIC) memset(&g_ban, 0, sizeof(g_ban));
			fclose(f);
		}
	}
	if (g_ban.until == ~0ULL) return ~0ULL;
	u64 now = osGetTime();
	return g_ban.until > now ? (g_ban.until - now + 999) / 1000 : 0;
}

static bool ban_offline(void) { return ban_secs() != 0 && g_ban.offline; }

static void ban_set(bool offline, u32 secs)
{
	g_banRead = true;
	g_ban.magic = BAN_MAGIC;
	g_ban.offline = offline;
	g_ban.until = secs == 0 ? 0 : (secs == 0xFFFFFFFFu ? ~0ULL : osGetTime() + (u64)secs * 1000);
	if (!secs) { remove(BAN_PATH); return; }
	FILE *f = fopen(BAN_PATH, "wb");
	if (!f) return;
	fwrite(&g_ban, sizeof(g_ban), 1, f);
	fclose(f);
}

static void ban_text(char *out, size_t n)
{
	u64 s = ban_secs();
	if (s == ~0ULL)      snprintf(out, n, "YOU ARE BANNED FOREVER");
	else if (s >= 86400) snprintf(out, n, "BANNED: %d DAYS LEFT", (int)((s + 86399) / 86400));
	else if (s >= 3600)  snprintf(out, n, "BANNED: %d HOURS LEFT", (int)((s + 3599) / 3600));
	else                 snprintf(out, n, "BANNED: %d MINUTES LEFT", (int)((s + 59) / 60));
}

'''
CASE = '''case 'K':                                          /* ban news: offline flag, seconds */
		if (len >= 6) ban_set(m[1] != 0, (u32)m[2] | ((u32)m[3] << 8) | ((u32)m[4] << 16) | ((u32)m[5] << 24));
		break;
	'''

patch("static void net_handle(const u8 *m, int len)", lambda m: CODE + m.group(0), "net_handle")
patch("case 'F': g_net.full = true;", lambda m: CASE + m.group(0), "the message list")
patch("if (goOffline) {", lambda m: "if (goOffline && ban_offline()) {\n\t\t\tban_text(g_menuNote, sizeof(g_menuNote));\n\t\t} else if (goOffline) {", "the offline button")
patch("return_to_menu(st);", lambda m: "if (ban_secs()) ban_text(st, sizeof(st));\n\t" + m.group(0), "the disconnect message")
open(PATH, "w", encoding="utf-8").write(src)
print("banning patched")
