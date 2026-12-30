/*
 * Small calls at the end of 3.0's table: WinValidateHandle of the
 * display's window, a form's, one off the screen and what is none;
 * FrmValidatePtr of a form drawn, one not, one spoilt; SysGetStackInfo;
 * HwrLCDGetDepth; DbgControl and HostControl; and those of no routine.
 */

#include "alerts.h"

extern Boolean WindowValid(WinHandle window)
    SYS_TRAP(sysTrapWinValidateHandle);
extern Boolean FormValid(FormType *form)
    SYS_TRAP(sysTrapFrmValidatePtr);
extern Boolean StackInfo(MemPtr *start, MemPtr *end)
    SYS_TRAP(0xA33D);
extern UInt16 Depth(UInt16 request)
    SYS_TRAP(0xA33F);
extern UInt32 Dbg(UInt16 selector)
    SYS_TRAP(0xA341);
extern UInt32 Host(UInt16 selector)
    SYS_TRAP(0xA344);
extern UInt32 NoneA328(void)
    SYS_TRAP(0xA328);
extern UInt32 NoneA346(void)
    SYS_TRAP(0xA346);
extern UInt32 NoneA347(void)
    SYS_TRAP(0xA347);
extern UInt32 NoneA348(void)
    SYS_TRAP(0xA348);
extern UInt32 NoneA349(void)
    SYS_TRAP(0xA349);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    WinHandle window;
    UInt16 err;
    MemPtr start, end;
    UInt8 *copy;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    alertsOpen();
    ALERTS("WinValidateHandle", "nil", (Boolean)WindowValid(0));
    number("WinValidateHandle", "the display's", (Boolean)WindowValid(WinGetDisplayWindow()));
    window = WinCreateOffscreenWindow(30, 20, screenFormat, &err);
    number("WinValidateHandle", "off the screen", (Boolean)WindowValid(window));
    WinDeleteWindow(window, false);

    form = FrmNewForm(1000, "Valid", 10, 20, 100, 60, false, frmNoSelectedControl, 0, 0);
    number("WinValidateHandle", "a form's", (Boolean)WindowValid(FrmGetWindowHandle(form)));
    ALERTS("FrmValidatePtr", "nil", (Boolean)FormValid(0));
    number("FrmValidatePtr", "a form", (Boolean)FormValid(form));
    FrmDrawForm(form);
    number("FrmValidatePtr", "a form drawn", (Boolean)FormValid(form));
    copy = MemPtrNew(MemPtrSize(form));
    MemMove(copy, form, MemPtrSize(form));
    number("FrmValidatePtr", "a copy", (Boolean)FormValid((FormType *)copy));
    MemPtrFree(copy);
    copy = MemPtrNew(40);
    MemSet(copy, 40, 0);
    number("FrmValidatePtr", "nought", (Boolean)FormValid((FormType *)copy));
    MemPtrFree(copy);
    form->focus = 30;
    number("FrmValidatePtr", "its focus past its objects", (Boolean)FormValid(form));
    form->focus = noFocus;
    FrmDeleteForm(form);

    number("SysGetStackInfo", "", (Boolean)StackInfo(&start, &end));
    number("SysGetStackInfo", "its size", (UInt8 *)end - (UInt8 *)start);
    number("SysGetStackInfo", "this in it", (UInt32)&start > (UInt32)start && (UInt32)&start < (UInt32)end);
    number("HwrLCDGetDepth", "0", (Int16)Depth(0));
    number("HwrLCDGetDepth", "1", (Int16)Depth(1));
    number("DbgControl", "0", Dbg(0));
    number("HostControl", "0", Host(0));
    ALERTS("A328", "", NoneA328());
    ALERTS("A346", "", NoneA346());
    ALERTS("A347", "", NoneA347());
    ALERTS("A348", "", NoneA348());
    ALERTS("A349", "", NoneA349());
    alertsClose();
    probeEnd();
    return 0;
}
