/*
 * What the commonest calls leave in the registers a caller may not rely on:
 * D1 and D2, each set to a known number before the call. D1's low
 * word is four times the call's number where the routine leaves the
 * dispatcher's work there.
 */

#include "probe.h"

static UInt32 regs[3];

#define SET asm volatile("move.l #0x11112222,%%d1\n\tmove.l #0x33334444,%%d2" : : : "d1", "d2")
#define KEEP asm volatile("movem.l %%d0-%%d2,%0" : "=m"(kept))
#define AFTER(name, call) do { struct { UInt32 r[3]; } kept; SET; call; KEEP; \
    regs[0] = kept.r[0]; regs[1] = kept.r[1]; regs[2] = kept.r[2]; tell(name); } while (0)

static void tell(const Char *name)
{
    Char text[40];

    probeHex(text, (UInt8 *)&regs[1], 8);
    probe("D1 D2", name, text);
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static UInt8 bytes[64], other[64];
    EventType event;
    RectangleType r;
    UInt16 error;
    MemHandle handle;
    MemPtr pointer;
    Int16 x, y;
    Boolean down;
    Char text[32];

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    AFTER("TimGetTicks", TimGetTicks());
    AFTER("TimGetSeconds", TimGetSeconds());
    AFTER("SysRandom", SysRandom(0));
    AFTER("SysRandom 5", SysRandom(5));
    AFTER("MemMove 16", MemMove(bytes, other, 16));
    AFTER("MemMove 7", MemMove(bytes, other, 7));
    AFTER("MemSet 16", MemSet(bytes, 16, 0));
    AFTER("MemSet 7", MemSet(bytes, 7, 0));
    AFTER("StrCopy", StrCopy(text, "abc"));
    AFTER("StrCat", StrCat(text, "def"));
    AFTER("StrLen", StrLen(text));
    AFTER("StrCompare", StrCompare(text, "abd"));
    AFTER("StrIToA 0", StrIToA(text, 0));
    AFTER("StrIToA 123", StrIToA(text, 123));
    AFTER("StrAToI", StrAToI(text));
    AFTER("MemHandleNew", handle = MemHandleNew(100));
    AFTER("MemHandleLock", pointer = MemHandleLock(handle));
    AFTER("MemPtrSize", MemPtrSize(pointer));
    AFTER("MemHandleUnlock", MemHandleUnlock(handle));
    AFTER("MemHandleFree", MemHandleFree(handle));
    AFTER("MemPtrNew", pointer = MemPtrNew(100));
    AFTER("MemPtrFree", MemPtrFree(pointer));
    AFTER("RctSetRectangle", RctSetRectangle(&r, 10, 10, 20, 20));
    AFTER("RctPtInRectangle", RctPtInRectangle(12, 12, &r));
    AFTER("WinDrawLine", WinDrawLine(0, 20, 30, 20));
    AFTER("WinEraseLine", WinEraseLine(0, 20, 30, 20));
    AFTER("WinDrawRectangle", WinDrawRectangle(&r, 0));
    AFTER("WinEraseRectangle", WinEraseRectangle(&r, 0));
    AFTER("WinDrawChars", WinDrawChars("ab", 2, 0, 30));
    AFTER("WinEraseChars", WinEraseChars("ab", 2, 0, 30));
    AFTER("WinGetDrawWindow", WinGetDrawWindow());
    AFTER("FntSetFont", FntSetFont(stdFont));
    AFTER("FntCharsWidth", FntCharsWidth("ab", 2));
    AFTER("FntLineHeight", FntLineHeight());
    AFTER("KeyCurrentState", KeyCurrentState());
    AFTER("EvtGetPen", EvtGetPen(&x, &y, &down));
    AFTER("EvtEventAvail", EvtEventAvail());
    AFTER("EvtSysEventAvail", EvtSysEventAvail(true));
    AFTER("EvtGetEvent", EvtGetEvent(&event, 0));
    AFTER("SysHandleEvent", SysHandleEvent(&event));
    AFTER("MenuHandleEvent", MenuHandleEvent(NULL, &event, &error));
    AFTER("EvtFlushPenQueue", EvtFlushPenQueue());
    AFTER("SysTaskDelay 1", SysTaskDelay(1));
    AFTER("DmGetLastErr", DmGetLastErr());
    AFTER("FtrGet", FtrGet(sysFtrCreator, sysFtrNumROMVersion, &regs[0]));
    probeEnd();
    return 0;
}
