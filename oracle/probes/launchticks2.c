/* As launchticks, the program 30 KB longer, to show whether a program's
 * size moves the ticks it is launched at. */

static const char padding[30000] = {1};

#define PilotMain PilotMainOfLaunchticks
#include "launchticks.c"
#undef PilotMain

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    return PilotMainOfLaunchticks(cmd, cmdPBP, launchFlags) + (padding[0] - 1);
}
