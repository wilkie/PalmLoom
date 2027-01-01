/*
 * What a form's handler finds in D3 to D7 as it is called, each set to a
 * value of the probe's before: by FrmDispatchEvent, by FrmSaveAllForms and
 * by FrmCloseAllForms; and what the caller has in them after. A handler
 * that answers a D3 it has never set, as Alog's, answers what is found.
 */

#include "probe.h"

static UInt32 found[5], after[5];

Boolean handler(EventType *e) __asm__("handler");
void keep(UInt32 *registers) __asm__("keep");
void keep_after(UInt32 *registers) __asm__("keep_after");
void call_trap(UInt16 which, EventType *e) __asm__("call_trap");

__asm__(
    ".text\n.even\nhandler:\n"
    "movem.l %d3-%d7,-(%sp)\n"
    "pea (%sp)\n"
    "bsr keep\n"
    "addq.l #4,%sp\n"
    "movem.l (%sp)+,%d3-%d7\n"
    "moveq #0,%d0\n"
    "rts\n"
    ".even\ncall_trap:\n"
    "link %fp,#0\n"
    "movem.l %d3-%d7,-(%sp)\n"
    "move.w 10(%fp),%d0\n"
    "move.l #0x33333333,%d3\n"
    "move.l #0x44444444,%d4\n"
    "move.l #0x55555555,%d5\n"
    "move.l #0x66666666,%d6\n"
    "move.l #0x77777777,%d7\n"
    "move.l 12(%fp),-(%sp)\n"
    "cmp.w #1,%d0\n"
    "beq 1f\n"
    "cmp.w #2,%d0\n"
    "beq 2f\n"
    "trap #15\n"
    "dc.w 0xA1A0\n"
    "bra 3f\n"
    "1: trap #15\n"
    "dc.w 0xA1A2\n"
    "bra 3f\n"
    "2: trap #15\n"
    "dc.w 0xA1A1\n"
    "3: addq.l #4,%sp\n"
    "movem.l %d3-%d7,-(%sp)\n"
    "pea (%sp)\n"
    "bsr keep_after\n"
    "lea 24(%sp),%sp\n"
    "movem.l (%sp)+,%d3-%d7\n"
    "unlk %fp\n"
    "rts\n");

void keep(UInt32 *registers)
{
    MemMove(found, registers, sizeof found);
}

void keep_after(UInt32 *registers)
{
    MemMove(after, registers, sizeof after);
}

static void tell(const Char *args)
{
    Char text[60];

    probeHex(text, (UInt8 *)found, 20);
    probe("found", args, text);
    probeHex(text, (UInt8 *)after, 20);
    probe("after", args, text);
    MemSet(found, sizeof found, 0xEE);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    MemSet(&event, sizeof event, 0);
    form = FrmNewForm(1200, NULL, 0, 0, 160, 160, false, 0, 0, 0);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, handler);
    FrmDrawForm(form);
    call_trap(0, &event);
    tell("dispatched");
    call_trap(1, &event);
    tell("saved");
    call_trap(2, &event);
    tell("closed");
    probeEnd();
    return 0;
}
