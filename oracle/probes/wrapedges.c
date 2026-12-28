/*
 * FntWordWrap where a line is full: at every width from 1 to 60, of texts
 * whose spaces, tabs and newlines come at the width or past it: one space,
 * several, a tab, and a newline after a space, a word or several spaces.
 * Each string's lengths, a width a number, are one record a dozen widths.
 */

#include "probe.h"

static const Char *texts[] = {
    "word word",
    "word   word",
    "word    \nword",
    "wo wo   \nwo",
    "wo wo \nwo",
    "wo wo\nwo",
    "word\tword",
    "wo\t\two",
    "wo \t wo",
    "    word",
    "     \nword",
    "word ",
    "word\n",
    "a b c d e",
    "word\t\nword",
    "wo w\t\nwo",
};
#define TEXTS (sizeof texts / sizeof texts[0])
#define WIDTHS 60
#define A_RECORD 12

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char args[40], *p;
    UInt16 t, w;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    FntSetFont(stdFont);
    for (t = 0; t < TEXTS; t++) {
        p = probeResult;
        for (w = 1; w <= WIDTHS; w++) {
            p = probeNumber(p, FntWordWrap(texts[t], w));
            *p++ = ' ';
            *p = 0;
            if (w % A_RECORD == 0) {
                p[-1] = 0;
                StrCopy(args, "text ");
                p = probeNumber(args + 5, t);
                StrCopy(p, " to width ");
                probeNumber(p + 10, w);
                probe("FntWordWrap", args, probeResult);
                p = probeResult;
            }
        }
    }
    probeEnd();
    return 0;
}
