#!/usr/bin/env python3
"""Quit-crash fix.  GitHub runs this on source/main.c before building.
1) waits properly for the network thread before the game closes
2) writes each closing step to sdmc:/gt3ds_quit.txt, so a crash shows where it happened
"""
import os, sys

path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source", "main.c")
src = open(path, encoding="utf-8", newline="").read().replace("\r\n", "\n")

def swap(old, new):
    global src
    if src.count(old) != 1:
        sys.exit("PATCH ERROR: expected exactly one of: " + old)
    src = src.replace(old, new)

if "quit_log" not in src:
    # wait up to 15 s (was 1.5 s), then give the thread a moment to finish completely
    swap("for (int i = 0; i < 150 && g_nt.threads > 0; i++) svcSleepThread(10000000LL);",
         "for (int i = 0; i < 1500 && g_nt.threads > 0; i++) svcSleepThread(10000000LL);\n"
         "\tsvcSleepThread(200000000LL);")

    swap("int main(int argc, char **argv)",
         'static void quit_log(const char *step)\n'
         '{\n'
         '\tFILE *f = fopen("sdmc:/gt3ds_quit.txt", "a");\n'
         '\tif (!f) return;\n'
         '\tfprintf(f, "%s (network threads: %d)\\n", step, (int)g_nt.threads);\n'
         '\tfclose(f);\n'
         '}\n\n'
         'int main(int argc, char **argv)')

    swap("\tnt_shutdown();\n\tvoice_stop();\n\tsfx_shutdown();\n",
         '\tremove("sdmc:/gt3ds_quit.txt");\n'
         '\tquit_log("1 closing network");\n'
         '\tnt_shutdown();\n'
         '\tquit_log("2 closing voice");\n'
         '\tvoice_stop();\n'
         '\tquit_log("3 closing sound");\n'
         '\tsfx_shutdown();\n'
         '\tquit_log("4 closing graphics");\n')

    swap("\tC3D_Fini();\n\tgfxExit();\n",
         '\tC3D_Fini();\n\tgfxExit();\n\tquit_log("5 finished");\n')

    open(path, "w", encoding="utf-8", newline="\n").write(src)

print("quit fix applied")
