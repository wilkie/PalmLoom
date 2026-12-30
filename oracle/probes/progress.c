/*
 * The progress dialogs: PrgStartDialog with a title and none,
 * PrgUpdateDialog at once and not, PrgHandleEvent of each kind of event and
 * of none, PrgStopDialog; what the program's text routine is given; each
 * step pictured: a text of a line, of many, one the routine leaves to the
 * system, a bitmap, an error's, the Cancel button tapped, a timeout; and
 * what is there after.
 */

#include "alerts.h"
#include "picture.h"

/* 3.0's; the headers may have a later one. */
typedef struct {
    UInt16 stage;
    Char *text;
    UInt16 most;
    Char *message;
    UInt16 error;
    UInt16 bitmap;
    UInt8 flags; /* cancelled, details, changed, timed out */
    UInt8 unused;
    UInt32 timeout;
} Asked;

typedef Boolean (*TextProc)(Asked *asked);

extern void *Start(const Char *title, TextProc text)
    SYS_TRAP(0xA312);
extern void Stop(void *progress, Boolean force)
    SYS_TRAP(0xA313);
extern void Update(void *progress, UInt16 error, UInt16 stage, const Char *message, Boolean now)
    SYS_TRAP(0xA314);
extern Boolean Handle(void *progress, EventType *event)
    SYS_TRAP(0xA315);

static Int16 calls;
static UInt32 timeout;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Boolean text(Asked *asked)
{
    Char args[12], *p;

    probeNumber(args, ++calls);
    p = probeNumber(probeResult, asked->stage);
    *p++ = ' ';
    p = probeNumber(p, asked->most);
    *p++ = ' ';
    p = probeNumber(p, asked->error);
    *p++ = ' ';
    p = probeNumber(p, asked->bitmap);
    *p++ = ' ';
    p = probeNumber(p, asked->flags & 0xF0);
    *p++ = ' ';
    p = probeNumber(p, asked->timeout != 0);
    *p++ = ' ';
    StrCopy(p, asked->message);
    probe("text", args, probeResult);
    if (timeout) {
        asked->timeout = TimGetTicks() + timeout;
        timeout = 0;
    }
    switch (asked->stage) {
    case 1:
        StrCopy(asked->text, "Connecting");
        break;
    case 2:
        StrCopy(asked->text, "Sending a long piece of text that has to be put on more than one line: ");
        StrCat(asked->text, asked->message);
        asked->bitmap = 10007;
        break;
    case 3:
        StrCopy(asked->text, "One\nTwo\nThree\nFour\nFive\nSix");
        break;
    case 4:
        asked->flags &= ~0x20;
        break;
    default:
        return false;
    }
    return true;
}

/* Handles what is queued until there is nothing. */
static void handled(const Char *args, void *progress)
{
    EventType event;
    Int16 count = 0, kept = 0;

    do {
        EvtGetEvent(&event, 0);
        kept += Handle(progress, &event);
        count++;
    } while (event.eType != nilEvent && count < 20);
    number("PrgHandleEvent", args, kept);
}

static void key(const Char *args, void *progress, UInt16 character)
{
    EventType event;

    MemSet(&event, sizeof event, 0);
    event.eType = keyDownEvent;
    event.data.keyDown.chr = character;
    number("PrgHandleEvent", args, Handle(progress, &event));
}

static void ok(const Char *args, void *progress)
{
    EventType event;

    MemSet(&event, sizeof event, 0);
    event.eType = ctlSelectEvent;
    event.data.ctlSelect.controlID = 11603;
    number("PrgHandleEvent", args, Handle(progress, &event));
}

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40], *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    StrCopy(p, " after ");
    probeNumber(p + 7, after);
    probe("pen", args, "200");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    void *progress;
    UInt32 since;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    alertsOpen();
    WinDrawChars("Behind", 6, 20, 100);
    progress = Start("Progress", text);
    number("PrgStartDialog", "a title", progress != 0);
    number("its chunk", "", MemPtrSize(progress));
    picture("started");
    Update(progress, 0, 1, 0, true);
    picture("stage 1");
    Update(progress, 0, 2, "a note", false);
    picture("stage 2 not yet drawn");
    handled("stage 2", progress);
    picture("stage 2");
    Update(progress, 0, 2, "a note", true);
    Update(progress, 0, 2, "another", true);
    picture("another note");
    Update(progress, 0, 3, 0, true);
    picture("lines");
    Update(progress, 0, 4, 0, true);
    picture("text not changed");
    timeout = 20;
    Update(progress, 0, 1, 0, true);
    SysTaskDelay(30);
    number("PrgHandleEvent", "none, timed out", Handle(progress, 0));
    key("details", progress, 12);
    key("270", progress, 270);
    key("276", progress, 276);
    key("a", progress, 'a');
    picture("keys");
    ok("cancel", progress);
    picture("cancelled");
    handled("cancelled", progress);
    ok("cancel again", progress);
    Stop(progress, false);
    picture("stopped");

    progress = Start(0, text);
    picture("no title");
    Update(progress, 5377, 1, 0, true);
    picture("an error");
    ask(80, 146, 1000);
    since = TimGetTicks();
    Stop(progress, false);
    number("PrgStopDialog", "after an error, waited", TimGetTicks() - since > 50);
    picture("stopped after an error");

    progress = Start("A title longer than there is room for", text);
    Update(progress, 5378, 9, 0, true);
    picture("the system's text of an error");
    ok("ok after an error", progress);
    Stop(progress, true);
    picture("stopped by force");
    number("PrgHandleEvent", "nil", Handle(0, 0));
    Update(0, 0, 0, 0, true);
    Stop(0, true);
    alertsClose();
    probeEnd();
    return 0;
}
