/*
 * AbtShowAbout of the Memo Pad, the Calculator, the Launcher and a creator
 * of no program, by a program with a version longer than the form's place
 * for it: each form pictured by hash (picture.h) and tapped away. The name
 * is the program's asked about and the version the running program's.
 */

#include "probe.h"
#define PICTURE_LATER
#include "picture.h"

static void about(UInt32 creator, const Char *name)
{
    pictureLater(name, 1500);
    probe("pen", "tap 80 145 after 2000", "100");
    AbtShowAbout(creator);
    probe("AbtShowAbout", name, "returned");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    about('memo', "memo");
    about('calc', "calc");
    about('lnch', "lnch");
    AbtShowAbout('zzzz');
    probe("AbtShowAbout", "zzzz", "returned");
    picture("after");
    probeEnd();
    return 0;
}
