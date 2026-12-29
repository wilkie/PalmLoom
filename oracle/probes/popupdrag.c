/*
 * LstPopupList of ten items, four shown, with the pen put down by the
 * host once it is up: the arrows tapped, then an item; the pen dragged
 * from an item to another, beside the list, and off it and back; and held
 * below and above it, where it scrolls, lifted there or back on an item.
 * What it answers, the first item shown and the selected one after, and
 * the display (picture.h), also while the pen is held.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static ListType *list;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void pop(const Char *name, Int16 selected)
{
    LstSetSelection(list, selected);
    LstMakeItemVisible(list, selected);
    number("LstPopupList", name, LstPopupList(list));
    number("top item", name, list->topItem);
    number("selection", name, LstGetSelection(list));
    picture(name);
    SysTaskDelay(30);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3310);
    FrmSetActiveForm(form);
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3311));
    FrmDrawForm(form);

    probeNote("arrows");
    probe("pen", "tap 96 90 after 400", "300");
    pictureLater("paged down", 1000);
    probe("pen", "tap 96 54 after 1300", "300");
    pictureLater("paged up", 1900);
    probe("pen", "tap 96 54 after 2200", "300");
    probe("pen", "tap 60 66 after 2900", "300");
    pop("arrows, then an item", 1);

    probeNote("drags");
    probe("pen", "stroke 60,55 60,80 60,80 after 400", "500");
    pop("to another", 0);
    probe("pen", "stroke 60,55 130,60 130,60 after 400", "500");
    pop("beside", 0);
    probe("pen", "stroke 60,55 130,60 60,80 60,80 after 400", "700");
    pop("beside and back", 0);

    probeNote("held");
    probe("pen", "stroke 60,80 60,120 60,120 60,120 after 400", "1500");
    pictureLater("held below", 1500);
    pop("below", 3);
    probe("pen", "stroke 60,80 60,120 60,120 60,70 60,70 after 400", "1500");
    pop("below and back", 3);
    probe("pen", "stroke 60,55 60,30 60,30 60,30 after 400", "1500");
    pop("above", 9);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
