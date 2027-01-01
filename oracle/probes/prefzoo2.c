/*
 * 150 calls on preferences in a pseudo-random order, seed 2: those of two
 * programs, of three IDs, saved and not, set in every size and version,
 * taken away, and got into a buffer larger and smaller than they are, by
 * the calls of Palm OS 3.0 and of 1.0; and the system's choices. Each
 * record is the step and the numbers asked for; the answer, the size left
 * and the whole buffer, 0xAA before; and the last error.
 */

#include "probe.h"

static UInt32 seed = 2UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static const UInt32 programs[2] = { 'zooA', 'zooB' };
static const UInt16 sizes[8] = { 1, 2, 3, 8, 13, 20, 31, 40 };
/* The choices set, and how many values each has. */
static const UInt8 choices[5][2] = { { prefDateFormat, 8 }, { prefLongDateFormat, 13 }, { prefWeekStartDay, 2 }, { prefTimeFormat, 9 }, { prefNumberFormat, 5 } };

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static Char args[60];
    static UInt8 buffer[48];
    UInt16 step, i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (step = 0; step < 150; step++) {
        UInt16 call = any(20), which = any(2), id = any(3), size = sizes[any(8)], version = any(4), left;
        Boolean saved = any(2);
        Int32 answer = -9;
        const Char *name;
        Char *p = args;

        MemSet(buffer, sizeof buffer, 0xAA);
        left = size;
        p = next(p, step);
        p = next(p, which);
        p = next(p, id);
        p = next(p, size);
        p = next(p, version);
        next(p, saved);
        switch (call) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            name = "PrefSetAppPreferences";
            for (i = 0; i < size; i++)
                buffer[i] = (UInt8)(step * 3 + i);
            PrefSetAppPreferences(programs[which], id, version, buffer, size, saved);
            break;
        case 6:
            name = "PrefSetAppPreferences of none";
            PrefSetAppPreferences(programs[which], id, version, NULL, 0, saved);
            break;
        case 7: case 8: case 9: case 10: case 11: case 12:
            name = "PrefGetAppPreferences";
            answer = PrefGetAppPreferences(programs[which], id, buffer, &left, saved);
            break;
        case 13:
            name = "PrefGetAppPreferences of the size";
            left = 0;
            answer = PrefGetAppPreferences(programs[which], id, NULL, &left, saved);
            break;
        case 14:
            name = "PrefSetAppPreferencesV10";
            for (i = 0; i < size; i++)
                buffer[i] = (UInt8)(step * 5 + i);
            PrefSetAppPreferencesV10(programs[which], version, buffer, size);
            break;
        case 15: case 16:
            name = "PrefGetAppPreferencesV10";
            answer = PrefGetAppPreferencesV10(programs[which], version, buffer, size);
            break;
        case 17:
            name = "PrefSetPreference";
            i = any(5);
            PrefSetPreference((SystemPreferencesChoice)choices[i][0], any(choices[i][1]));
            answer = PrefGetPreference((SystemPreferencesChoice)choices[i][0]);
            break;
        default:
            name = "PrefGetPreference";
            answer = PrefGetPreference((SystemPreferencesChoice)choices[any(5)][0]);
            break;
        }
        p = next(probeResult, answer);
        p = next(p, left);
        p = next(p, DmGetLastErr());
        probeHex(p, buffer, sizeof buffer);
        probe(name, args, probeResult);
    }
    probeEnd();
    return 0;
}
