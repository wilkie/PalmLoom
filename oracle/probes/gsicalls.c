/*
 * Graffiti's state indicator as a program places it itself: with no form,
 * over a gray patch, GsiSetLocation, GsiEnable and GsiSetShiftState of each
 * state, pictured on and off, and what GsiEnabled answers; GrfSetState
 * after, and what GrfGetState answers; then GsiInitialize; then a form with
 * an indicator of its own made active, drawn, moved, turned off, erased.
 */

#include "probe.h"
#include "picture.h"
#include <GraffitiShift.h>

static void enabled(const Char *when)
{
    probe("enabled", when, GsiEnabled() ? "yes" : "no");
}

static void patch(void)
{
    RectangleType r;

    RctSetRectangle(&r, 30, 30, 40, 40);
    WinDrawRectangle(&r, 0);
}

static void state(UInt16 lock, UInt16 shift, const Char *name)
{
    patch();
    GsiSetShiftState(lock, shift);
    picture(name);
}

static void graffiti(const Char *when)
{
    Boolean caps, num, automatic;
    UInt16 shift;
    Char *p;

    GrfGetState(&caps, &num, &shift, &automatic);
    p = probeNumber(probeResult, caps ? 1 : 0);
    *p++ = ' ';
    p = probeNumber(p, num ? 1 : 0);
    *p++ = ' ';
    probeNumber(p, shift);
    probe("graffiti", when, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    probeNote("placed");
    enabled("at launch");
    GsiSetLocation(40, 40);
    state(0, 3, "off");
    enabled("placed");
    patch();
    GsiEnable(true);
    enabled("on");
    picture("on");
    state(0, 0, "none");
    state(0, 1, "punctuation");
    state(0, 2, "extended");
    state(0, 3, "upper");
    state(0, 4, "lower");
    state(0, 5, "past");
    state(1, 0, "caps lock");
    state(2, 0, "num lock");
    state(3, 0, "both locks");
    state(1, 1, "caps lock and punctuation");
    graffiti("after");
    patch();
    GrfSetState(false, false, true);
    picture("GrfSetState upper");
    GrfSetState(false, false, false);
    picture("GrfSetState none");
    GsiSetLocation(55, 50);
    picture("moved");
    GsiSetShiftState(0, 1);
    picture("moved, drawn");
    GsiEnable(false);
    enabled("off");
    picture("turned off");
    patch();
    GsiSetShiftState(0, 2);
    GsiEnable(true);
    picture("on again");
    GsiInitialize();
    enabled("initialized");
    picture("initialized");
    GsiEnable(true);
    picture("initialized, on");
    GsiEnable(false);

    probeNote("form");
    form = FrmInitForm(1000);
    enabled("made");
    FrmSetActiveForm(form);
    enabled("active");
    GsiSetShiftState(0, 1);
    picture("active");
    FrmDrawForm(form);
    enabled("form drawn");
    picture("form drawn");
    GsiSetShiftState(1, 0);
    picture("form caps lock");
    GsiSetLocation(20, 100);
    GsiSetShiftState(0, 3);
    picture("form moved");
    GsiEnable(false);
    GrfSetState(true, false, false);
    picture("form off");
    FrmDrawForm(form);
    enabled("drawn again");
    picture("drawn again");
    FrmEraseForm(form);
    enabled("erased");
    FrmSetActiveForm(form);
    enabled("active again");
    GrfSetState(false, false, false);
    probeEnd();
    return 0;
}
