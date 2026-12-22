/*
 * FrmSetTitle on a form drawn: the form drawn, `drawn`; its title set
 * shorter, `shorter`; longer, `longer`; and FrmGetTitle's text after. The
 * same of a modal form, whose title is drawn across it: `dialog`,
 * `dialog shorter`, `dialog longer`. The forms are in settitle.rcp.
 */

#include "probe.h"
#include "picture.h"

static void title(FormType *form, const Char *args)
{
    probe("FrmGetTitle", args, FrmGetTitle(form));
}

static void retitle(FormType *form, const Char *name)
{
    Char shorter[32], longer[32];

    StrCopy(shorter, name);
    StrCat(shorter, "shorter");
    StrCopy(longer, name);
    StrCat(longer, "longer");
    FrmSetTitle(form, "Short");
    picture(shorter);
    title(form, shorter);
    FrmSetTitle(form, "A title longer than either");
    picture(longer);
    title(form, longer);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form, *dialog;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    retitle(form, "");

    dialog = FrmInitForm(1100);
    FrmSetActiveForm(dialog);
    FrmDrawForm(dialog);
    picture("dialog");
    retitle(dialog, "dialog ");
    FrmEraseForm(dialog);
    FrmDeleteForm(dialog);
    FrmSetActiveForm(form);
    FrmDeleteForm(form);

    probeEnd();
    return 0;
}
