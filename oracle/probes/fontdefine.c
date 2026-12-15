/*
 * FntDefineFont with a font of the probe's own, made here: characters A
 * to D, D not in it, 7 rows, B's table width 6 against its 4 columns in
 * the image. Defined as font 128, set, measured by each Font Manager
 * call, drawn with WinDrawChars, and the font pointer asked; defined
 * again, and as 129, then the standard font set back.
 */

#include "probe.h"
#include "picture.h"

/* The font, as FontType and the image, locations and widths after it. */
static UInt16 font[] = {
    0x9000, 'A', 'D', 6, 0, 0, 6, 7, 25, 6, 1, 0, 2,
    /* The image: 17 columns, two words a row, 7 rows. */
    0xF94E, 0x0000,
    0x8952, 0x8000,
    0x8B62, 0x0000,
    0xF942, 0x0000,
    0x8B62, 0x0000,
    0x8952, 0x8000,
    0x894E, 0x0000,
    /* Where each glyph begins in the image: A, B, C, D, missing, end. */
    0, 5, 9, 12, 12, 17,
    /* Offset and width: A 5, B 6, C 3, D none, missing 5, end. */
    0x0005, 0x0006, 0x0003, 0xFFFF, 0x0005, 0xFFFF
};

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FontID before;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    number("FntDefineFont", "128", FntDefineFont((FontID)128, (FontPtr)font));
    before = FntSetFont((FontID)128);
    number("FntSetFont", "128 answers", before);
    number("FntGetFont", "", FntGetFont());
    number("FntGetFontPtr", "is the font", FntGetFontPtr() == (FontPtr)font);
    number("FntCharWidth", "A", FntCharWidth('A'));
    number("FntCharWidth", "B", FntCharWidth('B'));
    number("FntCharWidth", "D", FntCharWidth('D'));
    number("FntCharWidth", "z", FntCharWidth('z'));
    number("FntCharsWidth", "ABCDz", FntCharsWidth("ABCDz", 5));
    number("FntLineHeight", "", FntLineHeight());
    number("FntCharHeight", "", FntCharHeight());
    number("FntBaseLine", "", FntBaseLine());
    number("FntDescenderHeight", "", FntDescenderHeight());
    number("FntAverageCharWidth", "", FntAverageCharWidth());
    WinEraseWindow();
    WinDrawChars("ABCDzA", 6, 10, 20);
    WinDrawInvertedChars("CAB", 3, 10, 40);
    picture("drawn");
    number("FntDefineFont", "128 again", FntDefineFont((FontID)128, (FontPtr)font));
    number("FntDefineFont", "129", FntDefineFont((FontID)129, (FontPtr)font));
    number("FntSetFont", "129 answers", FntSetFont((FontID)129));
    number("FntSetFont", "standard answers", FntSetFont(stdFont));
    probeEnd();
    return 0;
}
