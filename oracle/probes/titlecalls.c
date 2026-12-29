/*
 * FrmSetTitle, FrmCopyTitle and FrmGetTitle of forms drawn, each pictured
 * (picture.h), and FrmSetCategoryLabel.
 *
 * * `plain`: a title in a tab, copied over shorter, as wide, and longer.
 * * `wide` and `narrow`: a title whose bounds are as wide as the form, and
 *   narrower: drawn so, and then set shorter and longer.
 * * `dialog` and `unframed`: a modal form's with help, and one's without a
 *   frame, drawn, copied, and set; the first with the display drawn in,
 *   too.
 * * `none` and `empty`: a form without a title, and one with an empty one.
 * * `category`: a label at the right set to a shorter name, a longer, and
 *   one too long, the name after; and one not usable.
 */

#include "probe.h"
#include "picture.h"

static Char shortTitle[] = "Short";
static Char longTitle[] = "A title longer than it";

static void got(FormType *form, const Char *args)
{
    const Char *title = FrmGetTitle(form);

    probe("FrmGetTitle", args, title ? title : "nil");
}

static void named(const Char *form, const Char *what)
{
    Char name[40];

    StrCopy(name, form);
    StrCat(name, " ");
    StrCat(name, what);
    picture(name);
}

static FormType *shown(UInt16 id, Int16 bar)
{
    FormType *form = FrmInitForm(id);
    UInt16 i;

    for (i = 0; i < FrmGetNumberOfObjects(form); i++)
        if (bar && FrmGetObjectType(form, i) == frmTitleObj)
            ((FormTitleType *)FrmGetObjectPtr(form, i))->rect.extent.x = bar;
    WinEraseWindow();
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    return form;
}

static void titles(const Char *name, UInt16 id, Int16 bar)
{
    FormType *form = shown(id, bar);

    named(name, "drawn");
    FrmCopyTitle(form, "Copied");
    named(name, "copied");
    FrmCopyTitle(form, "Copied");
    named(name, "copied again");
    FrmCopyTitle(form, "Copied longer");
    named(name, "copied longer");
    FrmSetTitle(form, shortTitle);
    named(name, "set shorter");
    FrmSetTitle(form, longTitle);
    named(name, "set longer");
    if (id == 2610) {
        WinSetDrawWindow(WinGetDisplayWindow());
        FrmSetTitle(form, shortTitle);
        named(name, "on the display");
        WinSetDrawWindow(FrmGetWindowHandle(form));
    }
    got(form, name);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    WinSetDrawWindow(WinGetDisplayWindow());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static Char names[4][48] = {
        "Ab", "Business and more", "A name much too long for its place", "Shown",
    };
    static const Char *shapes[4] = { "shorter", "longer", "too long", "not usable" };
    FormType *form;
    UInt16 i, index;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    titles("plain", 2600, 0);
    titles("wide", 2600, 160);
    titles("narrow", 2600, 100);
    titles("dialog", 2610, 0);
    titles("unframed", 2620, 0);

    form = shown(2630, 0);
    got(form, "none");
    FrmSetTitle(form, shortTitle);
    FrmCopyTitle(form, longTitle);
    got(form, "none, after");
    picture("none");
    FrmDeleteForm(form);
    WinSetDrawWindow(WinGetDisplayWindow());

    form = shown(2600, 0);
    FrmSetTitle(form, "");
    picture("empty");
    got(form, "empty");
    FrmSetTitle(form, shortTitle);
    picture("empty no more");

    for (i = 0; i < 4; i++) {
        index = FrmGetObjectIndex(form, i == 3 ? 2602 : 2601);
        FrmSetCategoryLabel(form, index, names[i]);
        named("category", shapes[i]);
        probe("name", shapes[i], names[i]);
        probe("FrmGetLabel", shapes[i], FrmGetLabel(form, i == 3 ? 2602 : 2601));
    }
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
