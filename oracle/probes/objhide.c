/*
 * A form of an object of each kind, each by FrmHideObject twice and
 * FrmShowObject twice, with the form drawn and not, and a control made not
 * usable first: its attributes after, and the screen by hash (picture.h).
 * And a group of push buttons by FrmSetControlGroupSelection with none on,
 * one, and two, of a button in it, on already, and of one of another
 * group.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static UInt16 attributes(UInt16 index)
{
    UInt8 *at = FrmGetObjectPtr(form, index);

    switch (FrmGetObjectType(form, index)) {
    case frmControlObj:
        return *(UInt16 *)(at + 14);
    case frmFieldObj:
    case frmListObj:
    case frmTableObj:
    case frmScrollBarObj:
        return *(UInt16 *)(at + 10);
    case frmLabelObj:
        return *(UInt16 *)(at + 6);
    case frmGadgetObj:
        return *(UInt16 *)(at + 2);
    default:
        return 0;
    }
}

static void say(const Char *how, UInt16 index, Boolean seen)
{
    Char what[60];

    StrCopy(what, how);
    StrCat(what, " ");
    StrIToA(what + StrLen(what), FrmGetObjectId(form, index));
    StrIToH(probeResult, attributes(index));
    probe("attributes", what, probeResult);
    if (seen)
        picture(what);
}

static void objects(const Char *hide, const Char *show, Boolean seen)
{
    UInt16 index;

    for (index = 1; index < FrmGetNumberOfObjects(form); index++) {
        FrmHideObject(form, index);
        say(hide, index, seen);
        FrmHideObject(form, index);
        say("again", index, false);
        FrmShowObject(form, index);
        say(show, index, seen);
        FrmShowObject(form, index);
        say("shown again", index, false);
        if (seen && FrmGetObjectType(form, index) == frmControlObj) {
            CtlSetUsable(FrmGetObjectPtr(form, index), false);
            FrmHideObject(form, index);
            say("not usable, hidden", index, true);
            FrmShowObject(form, index);
        }
    }
}

static void group(const Char *name, UInt8 of, UInt16 id)
{
    UInt16 at;
    Char *p = probeResult;

    FrmSetControlGroupSelection(form, of, id);
    for (at = 3964; at <= 3967; at++)
        *p++ = CtlGetValue(object(at)) ? '1' : '0';
    *p++ = ' ';
    probeNumber(p, FrmGetControlGroupSelection(form, of));
    probe("group", name, probeResult);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3960);
    FrmSetActiveForm(form);
    objects("hidden, not drawn", "shown, not drawn", false);
    FrmDrawForm(form);
    picture("drawn");
    objects("hidden", "shown", true);

    group("none on", 1, 3965);
    group("one on", 1, 3966);
    group("on already", 1, 3966);
    CtlSetValue(object(3964), 1);
    group("two on", 1, 3965);
    CtlSetValue(object(3964), 1);
    CtlSetValue(object(3966), 1);
    group("three on, the last", 1, 3966);
    group("of another group", 1, 3967);
    group("the other group", 2, 3967);
    group("of the first, by the other", 2, 3964);
    probeEnd();
    return 0;
}
