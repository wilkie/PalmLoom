/*
 * More traps programs of the day call:
 *
 * * FplFToA of floats FplAToF and FplLongToFloat make, as WindDemo shows
 *   them: its answer and the text, and FplBase10Info of each, its
 *   answer, mantissa, exponent and sign; past the table of powers too.
 * * WinInitializeWindow of the form's window, as Wedge TV calls it after
 *   moving a field: the window's clip narrowed by WinSetClip, then
 *   WinGetClip after; the window's size, and whether its first ten bytes
 *   are as they were.
 */

#include "probe.h"

typedef struct {
    UInt32 man;
    Int16 exp;
    Int8 sign;
    Int8 unused;
} Fpl;

Err FplInit(void) SYS_TRAP(sysTrapFplInit);
void FplFree(void) SYS_TRAP(sysTrapFplFree);
void AToF(Fpl *result, const Char *s) SYS_TRAP(0xA0E2);
Err FToA(Fpl a, Char *s) SYS_TRAP(0xA0E1);
Err Base10Info(Fpl a, UInt32 *mantissa, Int16 *exponent, Int16 *sign) SYS_TRAP(0xA0E3);
void FplLong(Fpl *result, Int32 x) SYS_TRAP(sysTrapFplLongToFloat);
void InitializeWindow(WinHandle w) SYS_TRAP(0xA1F9);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void show(const Char *name, Fpl f)
{
    Char text[40];
    Char out[80];
    UInt32 mantissa = 0;
    Int16 exponent = 0, sign = 0;
    Err err;

    MemSet(text, sizeof text, 'x');
    text[sizeof text - 1] = 0;
    err = FToA(f, text);
    StrPrintF(out, "%d %s", err, text);
    probe("FplFToA", name, out);
    err = Base10Info(f, &mantissa, &exponent, &sign);
    StrPrintF(out, "%d %lu %d %d", err, mantissa, exponent, sign);
    probe("FplBase10Info", name, out);
}

static void floats(void)
{
    static const Char *texts[] = {"0", "1", "1.5", "-2.25", "123456789", "0.1",
        "3.14159", "1e3", "0.000001", "99999999999", "1e99", "1e98", "1e-99", "1e-92",
        "1e-93", "12345678", "-0", "9.99999999", "5e-90", "2.5e-2", "0.5", "7",
        "100", "4294967295", "1e10", "1e-10", "-1e50"};
    static const Int32 longs[] = {7, -7, 10, 100, 1, -1, 2147483647, 99999999};
    UInt16 i;
    Fpl f;
    Char name[24];

    FplInit();
    for (i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        AToF(&f, texts[i]);
        show(texts[i], f);
    }
    for (i = 0; i < sizeof longs / sizeof longs[0]; i++) {
        FplLong(&f, longs[i]);
        StrPrintF(name, "long %ld", longs[i]);
        show(name, f);
    }
    f.man = 0;
    f.exp = 5;
    f.sign = -1;
    show("nought of exponent 5", f);
    f.man = 0x80000000;
    f.exp = 16000;
    f.sign = 1;
    show("infinity", f);
    FplFree();
}

static void window(void)
{
    FormPtr form;
    WinHandle w, was;
    RectangleType r = {{10, 20, }, {30, 40}};
    Char out[40];
    UInt8 before[10];

    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    w = FrmGetWindowHandle(form);
    was = WinSetDrawWindow(w);
    WinSetClip(&r);
    MemMove(before, w, 10);
    WinSetDrawWindow(was);
    InitializeWindow(w);
    was = WinSetDrawWindow(w);
    WinGetClip(&r);
    StrPrintF(out, "%d %d %d %d", r.topLeft.x, r.topLeft.y, r.extent.x, r.extent.y);
    probe("WinInitializeWindow", "clip after", out);
    probeHex(probeResult, (UInt8 *)w, 4);
    probe("window", "size after", probeResult);
    number("window", "first ten bytes as they were", MemCmp(before, w, 10) == 0);
    number("WinInitializeWindow", "draw window after", WinGetDrawWindow() == w);
    WinSetDrawWindow(was);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    floats();
    window();
    probeEnd();
    return 0;
}
