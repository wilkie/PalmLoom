/*
 * FldScrollField down near the end of the text: a field of four lines,
 * holding first ten lines of linefeeds, "1" to "10", then a text that
 * wraps to six lines (the fields probe's), each scrolled to its top and
 * then down three lines at a time until it is no longer scrollable, then
 * by three more, and from the top by nine. Then the wrapping text, each
 * time inserted into the field emptied: as the insertion leaves it, down
 * a line twice, to its top and down three; set to offset 40 and down a
 * line; from the top down two and then one; up a line and down three;
 * down two as left; down a line five times. The field's lines after each:
 * its visible and blank lines, scroll position, whether scrollable up and
 * down, and FldGetScrollValues'.
 */

#include "probe.h"

static FormType *form;

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

static void lines(const Char *text, const Char *step, FieldType *f)
{
    UInt16 scroll, height, shown;
    Char name[40];
    Char *p;

    StrCopy(name, text);
    StrCat(name, " ");
    StrCat(name, step);
    FldGetScrollValues(f, &scroll, &height, &shown);
    p = probeNumber(probeResult, FldGetVisibleLines(f));
    p = field(p, FldGetNumberOfBlankLines(f));
    p = field(p, FldGetScrollPosition(f));
    p = field(p, FldScrollable(f, winUp));
    p = field(p, FldScrollable(f, winDown));
    p = field(p, scroll);
    p = field(p, height);
    field(p, shown);
    probe("visible blank position up down values", name, probeResult);
}

static void inserted(const Char *text, FieldType *f)
{
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
}

static void scrolled(const Char *text, FieldType *f)
{
    UInt16 i;

    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
    FldSetScrollPosition(f, 0);
    lines(text[0] == '1' ? "linefeeds" : "wrapped", "top", f);
    for (i = 0; i < 6 && FldScrollable(f, winDown); i++) {
        FldScrollField(f, 3, winDown);
        lines(text[0] == '1' ? "linefeeds" : "wrapped", "down 3", f);
    }
    FldScrollField(f, 3, winDown);
    lines(text[0] == '1' ? "linefeeds" : "wrapped", "down 3 more", f);
    FldSetScrollPosition(f, 0);
    FldScrollField(f, 9, winDown);
    lines(text[0] == '1' ? "linefeeds" : "wrapped", "down 9 from the top", f);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FieldType *f;
    static const Char tenLines[] = "1\n2\n3\n4\n5\n6\n7\n8\n9\n10";
    static const Char longText[] =
        "The quick brown fox jumps over the lazy dog. Pack my box with five dozen liquor jugs, and then some more words.";

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1300);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1302));
    scrolled(tenLines, f);
    scrolled(longText, f);
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, longText, StrLen(longText));
    lines("inserted", "as left", f);
    FldScrollField(f, 1, winDown);
    lines("inserted", "down 1", f);
    FldScrollField(f, 1, winDown);
    lines("inserted", "down 1 more", f);
    FldSetScrollPosition(f, 0);
    lines("inserted", "top", f);
    FldScrollField(f, 3, winDown);
    lines("inserted", "down 3", f);
    inserted(longText, f);
    FldSetScrollPosition(f, 40);
    lines("position 40", "set", f);
    FldScrollField(f, 1, winDown);
    lines("position 40", "down 1", f);
    inserted(longText, f);
    FldSetScrollPosition(f, 0);
    FldScrollField(f, 2, winDown);
    lines("down 2", "from the top", f);
    FldScrollField(f, 1, winDown);
    lines("down 2", "down 1", f);
    inserted(longText, f);
    FldScrollField(f, 1, winUp);
    lines("up 1", "as left", f);
    FldScrollField(f, 3, winDown);
    lines("up 1", "down 3", f);
    inserted(longText, f);
    FldScrollField(f, 2, winDown);
    lines("down 2", "as left", f);
    inserted(longText, f);
    {
        UInt16 i;

        for (i = 0; i < 5; i++) {
            FldScrollField(f, 1, winDown);
            lines("down 1", "again", f);
        }
    }
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
