/*
 * The word PhoneNumberLookup looks up, by addresses only one of which
 * each finds, so that it is pasted with nothing shown: a word of more
 * than eleven characters; a selection, of part of a word, of two words
 * and of more than eleven characters; a word after punctuation and one
 * with an accent; the insertion point after a word's first character,
 * and in its middle; and a result past a thousand characters, which does
 * not go by the clipboard. Then those that look up nothing, the
 * insertion point at the start of a word and after a space, whose list
 * the host cancels (oracle/host/record.lua). The form is in
 * phonewords.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

/* An address of a last name and a work phone. */
static void add(const Char *name, const Char *phone)
{
    static const UInt8 head[9] = {0x00, 0x04, 0x32, 0x10, 0x00, 0x00, 0x00, 0x09, 0x00};
    DmOpenRef db = DmOpenDatabase(0, DmFindDatabase(0, "AddressDB"), dmModeReadWrite);
    UInt16 at = dmMaxRecordIndex, n = StrLen(name) + 1, m = StrLen(phone) + 1;
    MemHandle h = DmNewRecord(db, &at, 9 + n + m);
    MemPtr p = MemHandleLock(h);

    DmWrite(p, 0, head, 9);
    DmWrite(p, 9, name, n);
    DmWrite(p, 9 + n, phone, m);
    MemHandleUnlock(h);
    DmReleaseRecord(db, at, true);
    DmCloseDatabase(db);
}

static FieldType *f;

/* A text for a record, a character past ASCII as a question mark. */
static const Char *plain(const Char *text)
{
    static Char kept[2][120];
    static UInt16 which;
    Char *to = kept[which ^= 1], *p = to;

    while (*text) {
        *p++ = (UInt8)*text < 0x7F ? *text : '?';
        text++;
    }
    *p = 0;
    return to;
}

static void look(const Char *text, UInt16 from, UInt16 to)
{
    UInt16 length = 0, a, b;
    Char args[32];
    UInt32 since;
    EventType e;

    StrCopy(args, plain(text));
    StrCat(args, " at ");
    probeNumber(args + StrLen(args), from);
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
    if (from == to)
        FldSetInsPtPosition(f, from);
    else
        FldSetSelection(f, from, to);
    ClipboardAddItem(clipboardText, "-", 1);
    ask(126, 153, 2500);
    since = TimGetTicks();
    PhoneNumberLookup(f);
    number("shown", args, TimGetTicks() - since > 200);
    if (FldGetTextLength(f) < 100)
        probe("PhoneNumberLookup", args, plain(FldGetTextPtr(f)));
    number("length", args, FldGetTextLength(f));
    number("insertion point", args, FldGetInsPtPosition(f));
    FldGetSelection(f, &a, &b);
    number("selection", args, a * 10000L + b);
    ClipboardGetItem(clipboardText, &length);
    number("clipboard", args, length);
    while (TimGetTicks() - since < 350)
        EvtGetEvent(&e, 10);
}

static Char longest[1200];

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    /* In the order the Address Book sorts them, after its two. */
    MemSet(longest, 1100, 'z');
    longest[0] = 'Z';
    add("Uwertyuiopasdf", "222");
    add("Rv\351x12", "333");
    add("Xi Yo", "444");
    add("Zorblatt", "555");
    add(longest, "111");
    form = FrmInitForm(1600);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1601));
    FrmSetFocus(form, FrmGetObjectIndex(form, 1601));

    look("call Uwertyuiopasdf now", 8, 8);
    look("the Uwertyuiopasdf now", 4, 18);
    look("a Zorbs b", 2, 6);
    look("to Xi Yo.", 3, 8);
    look("x.Zorb,y", 6, 6);
    look("(Zorb)", 3, 3);
    look("x_Zorb", 6, 6);
    look("a Rv\351x12", 7, 7);
    look("Uz", 1, 1);
    look("a Uz", 3, 3);
    look("a Zorb", 4, 4);
    look("Zorb", 4, 4);
    look("Zzzz", 4, 4);
    look("Zorb", 0, 0);
    look("a Zorb", 2, 2);
    look("a  b", 2, 2);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
