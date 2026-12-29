/*
 * GsiEnable, by a program that has placed no indicator, over a gray
 * screen, and what it leaves pictured by hash with its bounds
 * (picture.h); then with a form without one drawn, after one with. And
 * AbtShowAbout by a program without a version, of the Address Book and of
 * the program itself.
 */

#include "probe.h"
#define PICTURE_LATER
#include "picture.h"
#include <GraffitiShift.h>

static void about(UInt32 creator, const Char *name)
{
    pictureLater(name, 1500);
    probe("pen", "tap 80 145 after 2000", "100");
    AbtShowAbout(creator);
    probe("AbtShowAbout", name, "returned");
}

static void on(const Char *name)
{
    GsiSetShiftState(0, 1);
    GsiEnable(true);
    probe("enabled", name, GsiEnabled() ? "yes" : "no");
    picture(name);
    GsiEnable(false);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card;
    LocalID db;
    UInt32 creator;
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    WinEraseWindow();
    on("at launch");
    form = FrmInitForm(3990);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    form = FrmInitForm(3991);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    probe("enabled", "form without", GsiEnabled() ? "yes" : "no");
    on("form without");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    about('addr', "addr");
    SysCurAppDatabase(&card, &db);
    DmDatabaseInfo(card, db, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &creator);
    about(creator, "itself");
    probeEnd();
    return 0;
}
