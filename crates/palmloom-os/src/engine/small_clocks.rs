//! What the calls that cost the device nearly the same whatever they are
//! given cost it, in clocks; and what a few cost by what they are given.
//!
//! From the traces of 140 programs of the corpus, each of a program's own
//! calls there and here lined up one by one: the mean of what the device
//! took past what PalmLoom did, a sixth of the calls cut off at either end
//! (oracle/README.md, "What the calls of real programs cost").

use super::fields::{HANDLE, SINGLE_LINE};
use super::forms::{ATTR, LABEL, TITLE_FONT, USABLE, VISIBLE};
use super::{Engine, Stop};

/// The calls' clocks, by selector.
const CLOCKS: &[(u16, f64)] = &[
    (0xA007, 300.0), // MemNumHeaps
    (0xA00B, 12_900.0), // MemHeapFreeBytes
    (0xA00D, 754.0), // MemHeapFlags
    (0xA014, 822.0), // MemPtrRecoverHandle
    (0xA016, 750.0), // MemPtrSize
    (0xA018, 1_340.0), // MemPtrHeapID
    (0xA01C, 5_646.0), // MemPtrResize
    (0xA01F, 3_624.0), // MemHandleLockCount
    (0xA020, 310.0), // MemHandleToLocalID
    (0xA023, 480.0), // MemLocalIDToGlobal
    (0xA024, 262.0), // MemLocalIDKind
    (0xA02D, 3_652.0), // MemHandleSize
    (0xA030, 4_530.0), // MemHandleDataStorage
    (0xA037, 4_100.0), // MemSetDebugMode
    (0xA03A, 220.0), // MemNumCards
    (0xA03E, 250.0), // MemHeapDynamic
    (0xA043, 16_350.0), // DmNumDatabases
    (0xA044, 10_144.0), // DmGetDatabase
    (0xA04C, 590.0), // DmOpenDatabaseInfo
    (0xA04E, 772.0), // DmGetLastErr
    (0xA050, 930.0), // DmRecordInfo
    (0xA051, 4_620.0), // DmSetRecordInfo
    (0xA054, 5_211.0), // DmMoveRecord
    (0xA056, 15_020.0), // DmRemoveRecord
    (0xA070, 1_140.0), // DmQueryNextInCategory
    (0xA071, 530.0), // DmNumRecordsInCategory
    (0xA072, 1_850.0), // DmPositionInCategory
    (0xA073, 1_190.0), // DmSeekRecordInCategory
    (0xA077, 6_500.0), // DmStrCopy
    (0xA07B, 410.0), // DmFindRecordByID
    (0xA07C, 340.0), // DmGetAppInfoID
    (0xA07D, 1_596.0), // DmFindSortPositionV10
    (0xA085, 314.0), // ErrSetJump
    (0xA088, 768.0), // ErrExceptionList
    (0xA0AC, 1_700.0), // SysCurAppDatabase
    (0xA0B6, 1_570.0), // SysBatteryInfoV20
    (0xA0BA, 3_670.0), // SysLibFind
    (0xA0C1, 17_230.0), // SysFormPointerArrayToStrings
    (0xA0CB, 1_800.0), // StrIToH
    (0xA0CF, 290.0), // StrToLower
    (0xA0E1, 393_000.0), // FplFToA
    (0xA0E5, 950.0), // FplFloatToLong
    (0xA0E7, 2_850.0), // FplMul
    (0xA0E8, 1_080.0), // FplAdd
    (0xA0E9, 1_000.0), // FplSub
    (0xA0EA, 2_830.0), // FplDiv
    (0xA0FD, 1_440.0), // TimDateTimeToSeconds
    (0xA0FE, 7_600.0), // TimAdjust
    (0xA108, 7_400.0), // CategorySetTriggerLabel
    (0xA10E, 340.0), // CtlEraseControl
    (0xA111, 250.0), // CtlGetValue
    (0xA113, 260.0), // CtlGetLabel
    (0xA116, 4_556.0), // CtlHitControl
    (0xA117, 308.0), // CtlSetEnabled
    (0xA118, 320.0), // CtlSetUsable
    (0xA119, 268.0), // CtlEnabled
    (0xA134, 5_940.0), // FldCut
    (0xA138, 640.0), // FldGetBounds
    (0xA139, 250.0), // FldGetTextPtr
    (0xA13A, 299.0), // FldGetSelection
    (0xA13B, 469.0), // FldHandleEvent
    (0xA13C, 6_900.0), // FldPaste
    (0xA141, 368.0), // FldSetFont
    (0xA142, 2_272.0), // FldSetSelection
    (0xA145, 2_290.0), // FldGetInsPtPosition
    (0xA146, 2_150.0), // FldSetInsPtPosition
    (0xA147, 15_400.0), // FldSetScrollPosition
    (0xA149, 2_430.0), // FldGetTextHeight
    (0xA14A, 246.0), // FldGetTextAllocatedSize
    (0xA14B, 246.0), // FldGetTextLength
    (0xA14D, 440.0), // FldScrollable
    (0xA14F, 266.0), // FldGetAttributes
    (0xA150, 260.0), // FldSetAttributes
    (0xA154, 360.0), // FldCompactText
    (0xA155, 250.0), // FldDirty
    (0xA15A, 260.0), // FldGetMaxChars
    (0xA15C, 360.0), // FldSetUsable
    (0xA160, 290.0), // FldSetDirty
    (0xA167, 230.0), // FntCharHeight
    (0xA168, 274.0), // FntLineHeight
    (0xA169, 300.0), // FntAverageCharWidth
    (0xA16A, 460.0), // FntCharWidth
    (0xA175, 280.0), // FrmGetActiveFormID
    (0xA178, 246.0), // FrmGetFocus
    (0xA17B, 3_418.0), // FrmGetFormBounds
    (0xA17C, 234.0), // FrmGetWindowHandle
    (0xA17D, 250.0), // FrmGetFormId
    (0xA17E, 780.0), // FrmGetFormPtr
    (0xA17F, 320.0), // FrmGetNumberOfObjects
    (0xA181, 980.0), // FrmGetObjectId
    (0xA182, 560.0), // FrmGetObjectType
    (0xA186, 1_140.0), // FrmGetObjectPosition
    (0xA187, 1_114.0), // FrmSetObjectPosition
    (0xA188, 1_190.0), // FrmGetControlValue
    (0xA189, 1_400.0), // FrmSetControlValue
    (0xA18E, 6_660.0), // FrmGetLabel
    (0xA190, 1_110.0), // FrmGetTitle
    (0xA196, 2_400.0), // FrmUpdateScrollers
    (0xA197, 620.0), // FrmGetFirstForm
    (0xA198, 260.0), // FrmVisible
    (0xA19C, 7_280.0), // FrmPopupForm
    (0xA19D, 4_200.0), // FrmUpdateForm
    (0xA19E, 18_200.0), // FrmReturnToForm, past the bits put back and `closed_clocks`
    (0xA19F, 262.0), // FrmSetEventHandler
    (0xA1A2, 4_050.0), // FrmSaveAllForms
    (0xA1A4, 642.0), // FrmSetGadgetData
    (0xA1AB, 300.0), // InsPtEnable
    (0xA1B0, 230.0), // LstSetDrawFunction
    (0xA1B3, 240.0), // LstGetSelection
    (0xA1B4, 338.0), // LstGetSelectionText
    (0xA1B6, 2_290.0), // LstSetHeight
    (0xA1B7, 1_470.0), // LstSetSelection
    (0xA1B8, 2_690.0), // LstSetListChoices
    (0xA1B9, 1_970.0), // LstMakeItemVisible
    (0xA1BA, 220.0), // LstGetNumberOfItems
    (0xA1C1, 390.0), // MenuEraseStatus
    (0xA1C2, 234.0), // MenuGetActiveMenu
    (0xA1C5, 290.0), // RctCopyRectangle
    (0xA1C6, 310.0), // RctInsetRectangle
    (0xA1C7, 270.0), // RctOffsetRectangle
    (0xA1CD, 3_550.0), // TblGetItemBounds
    (0xA1CF, 478.0), // TblGetItemInt
    (0xA1D0, 488.0), // TblSetItemInt
    (0xA1D1, 880.0), // TblSetItemStyle
    (0xA1D2, 340.0), // TblUnhighlightSelection
    (0xA1D4, 246.0), // TblGetNumberOfRows
    (0xA1D5, 620.0), // TblSetCustomDrawProcedure
    (0xA1D6, 640.0), // TblSetRowSelectable
    (0xA1D8, 620.0), // TblSetLoadDataProcedure
    (0xA1D9, 650.0), // TblSetSaveDataProcedure
    (0xA1DA, 600.0), // TblGetBounds
    (0xA1DB, 616.0), // TblSetRowHeight
    (0xA1DC, 608.0), // TblGetColumnWidth
    (0xA1DD, 610.0), // TblGetRowID
    (0xA1DE, 617.0), // TblSetRowID
    (0xA1E1, 440.0), // TblGetSelection
    (0xA1E2, 7_078.0), // TblInsertRow
    (0xA1E5, 6_700.0), // TblRedrawTable, past its rows (case:trapcost37)
    (0xA1E6, 617.0), // TblRowUsable
    (0xA1E7, 450.0), // TblReleaseFocus
    (0xA1E8, 390.0), // TblEditing
    (0xA1E9, 276.0), // TblGetCurrentField
    (0xA1EA, 654.0), // TblSetColumnUsable
    (0xA1EB, 610.0), // TblGetRowHeight
    (0xA1EC, 630.0), // TblSetColumnWidth
    (0xA1ED, 6_500.0), // TblGrabFocus
    (0xA1EF, 536.0), // TblFindRowID
    (0xA1F0, 4_294.0), // TblGetLastUsableRow
    (0xA1F1, 608.0), // TblGetColumnSpacing
    (0xA1F3, 613.0), // TblGetRowData
    (0xA1F4, 624.0), // TblSetRowData
    (0xA1F5, 614.0), // TblSetColumnSpacing
    (0xA1F6, 13_630.0), // WinCreateWindow
    (0xA1FC, 680.0), // WinSetActiveWindow
    (0xA1FF, 234.0), // WinGetActiveWindow
    (0xA201, 234.0), // WinGetFirstWindow
    (0xA202, 370.0), // WinEnableWindow
    (0xA20B, 270.0), // WinGetDisplayExtent
    (0xA20C, 400.0), // WinGetWindowExtent
    (0xA20D, 400.0), // WinDisplayToWindowPt
    (0xA20E, 314.0), // WinWindowToDisplayPt
    (0xA20F, 358.0), // WinGetClip
    (0xA212, 522.0), // WinClipRectangle
    (0xA223, 930.0), // WinGetPattern
    (0xA225, 310.0), // WinSetUnderlineMode
    (0xA22D, 219_690.0), // PrefSetPreferences
    (0xA231, 460.0), // SndSetDefaultVolume
    (0xA232, 420.0), // SndGetDefaultVolume
    (0xA234, 5_310.0), // SndPlaySystemSound
    (0xA25F, 786.0), // DayOfWeek
    (0xA260, 294.0), // DaysInMonth
    (0xA264, 3_800.0), // DateAdjust, within a month
    (0xA265, 6_126.0), // DateSecondsToDate
    (0xA268, 1_210.0), // TimeToAscii
    (0xA27A, 27_400.0), // FtrUnregister
    (0xA28E, 38_700.0), // GrfGetMacroName (case:trapcost36)
    (0xA297, 207_400.0), // PwdExists
    (0xA298, 207_400.0), // PwdVerify
    (0xA2A4, 500.0), // KeyRates
    (0xA2B3, 270.0), // SysInsertionSort, but its comparisons
    (0xA2CD, 400.0), // EvtSysEventAvail
    (0xA2CE, 910.0), // StrNCopy
    (0xA2E7, 370.0), // SclGetScrollBar
    (0xA2E9, 280.0), // SysTicksPerSecond
    (0xA2F0, 1_000.0), // FrmSetMenu
    (0xA2F2, 820.0), // DmFindSortPosition, but its comparisons
    (0xA303, 1_420.0), // FrmSetObjectBounds
    (0xA304, 450.0), // WinSetColors
    (0xA31F, 486.0), // TblSetItemFont
    (0xA324, 1_570.0), // SysBatteryInfo, as SysBatteryInfoV20
];

/// `Crc16CalcBlock`: 30,847 for 256 bytes.
const CRC_BYTE: f64 = 120.5;

/// A field's text freed as a form is deleted, and where its lines start
/// with it, had it any of its own; 10,150 by `FldFreeMemory`; with none,
/// some 420 (seven forms and 102 calls, traced).
const TEXT_FREED: f64 = 11_300.0;
const LINES_FREED: f64 = 4_900.0;
const NO_TEXT: f64 = 420.0;

impl Engine {
    /// The clocks of a call no other fit is had of, none where it was not
    /// measured.
    pub(super) fn small_clocks(&self, selector: u16) -> Result<f64, Stop> {
        Ok(match selector {
            0xA137 => if self.read32(self.arg32(0)? + HANDLE)? != 0 { 10_150.0 } else { NO_TEXT },
            // The system's preferences sought among the saved, 207,500 each
            // time: for `PwdSet` the old and the new password's, and the
            // old once more where one is given (case:security, traced).
            0xA299 => if self.arg32(0)? == 0 { 433_950.0 } else { 640_810.0 },
            0xA170 => self.deleted_clocks(self.form_arg()?)?,
            0xA259 => CRC_BYTE * f64::from(self.arg16(4)?),
            _ => CLOCKS
                .binary_search_by_key(&selector, |&(call, _)| call)
                .map_or(0.0, |found| CLOCKS[found].1),
        })
    }

    /// The calls whose clocks go by what they are given, each fitted to
    /// the traces of thirty played programs; any other, `small_clocks`.
    pub(super) fn worked_clocks(&mut self, selector: u16) -> Result<f64, Stop> {
        Ok(match selector {
            // FplLongToFloat: a number is shifted till its top bit is set.
            0xA0E4 => if self.arg32(4)? == 0 { 600.0 } else { 3_150.0 },
            // FldRecalculateField: nothing of a field of one line [read out:
            // +$36746]; another's lines laid again, 22,900 to 29,300.
            0xA13D => if self.read16(self.arg32(0)? + 10)? & SINGLE_LINE == 0 { 26_000.0 } else { 270.0 },
            // FldGrabFocus: one that has it already, little; the insertion
            // point placed where it shows. FldReleaseFocus: little but the
            // insertion point's (a pair of them timed: case:trapcost37;
            // seven calls of three programs', traced).
            0xA143 => self.grabbed_clocks(self.arg32(0)?, true)?,
            0xA144 => if self.has_focus(self.arg32(0)?)? { 420.0 } else { 300.0 },
            0xA16D => self.fitted_clocks()?,
            0xA18C => self.label_clocks()?,
            0xA191 | 0xA19A => self.title_clocks()?,
            // WinFillLine: WinDrawLine, its pattern set and put back.
            0xA217 => 1_500.0 + self.line_cost()?,
            0xA1C8 => self.point_clocks()?,
            // WinEraseRectangleFrame: WinDrawRectangleFrame, and more for
            // the corners of a round one.
            0xA21D => self.frame_cost(false)? + if self.arg16(0)? >> 8 == 0 { 1_460.0 } else { 7_250.0 },
            // DateToDays: the months before the date's added one by one.
            0xA263 => 1_000.0 + 395.0 * f64::from((self.arg16(0)? >> 5 & 15).saturating_sub(1)),
            // GrfSetState: with the upper shift, 126,000 to 190,000; what
            // it turns on is not found.
            0xA281 => if self.arg16(4)? >> 8 == 0 { 38_700.0 } else { 139_000.0 },
            // StrAToI: by its digits (138 of 16 programs', traced).
            0xA0CE => {
                let text = self.string(self.arg32(0)?)?;
                let digits = text.iter().skip_while(|&&c| c == b'-').take_while(|c| c.is_ascii_digit()).count();
                673.0 + 376.0 * f64::from(u32::try_from(digits).unwrap_or(0))
            }
            // TblEraseTable: its rectangle erased.
            0xA1CB => 2_000.0 + self.table_erased_clocks()?,
            // DateToDOWDMFormat, and DateToAscii with the month's name: a
            // string of the system's looked for through the program's own
            // resources (136 of 23 programs', traced).
            0xA266 if self.byte(self.cpu.registers.sp() + 6)? >= 7 => 44_200.0 + 402.3 * self.own_held(),
            0xA266 => 5_250.0,
            0xA267 => 44_000.0 + 402.3 * self.own_held(),
            _ => self.small_clocks(selector)?,
        })
    }

    /// A field given the focus, its insertion point placed where it shows
    /// (29 of seven programs', traced): what comes before the point is put
    /// there, Graffiti's shift after, `shift_clocks`.
    pub(super) fn grabbed_clocks(&mut self, field: u32, drawn: bool) -> Result<f64, Stop> {
        if self.has_focus(field)? {
            return Ok(300.0);
        }
        Ok(if drawn && self.insertion_shown(field)? { 5_000.0 } else { 2_000.0 })
    }

    /// Graffiti's shift set as a field about to take the focus asks,
    /// `GrfSetState`, spent after the insertion point is put there, whose
    /// blink is counted from before it (case:corpus/mindmastkeys,
    /// case:indicatorleft); in a form not drawn, its indicator not either
    /// (case:corpus/phonelogback).
    pub(super) fn shift_clocks(&mut self, field: u32, drawn: bool) -> Result<u64, Stop> {
        if self.has_focus(field)? || !self.takes_focus(field)? {
            return Ok(0);
        }
        Ok(match (self.shifts_empty(field)?, drawn && self.insertion_shown(field)?) {
            (true, true) => 137_750,
            (true, false) => 119_500,
            (false, _) => 39_450,
        })
    }

    /// `RctPtInRectangle`: the four sides asked one after another, done at
    /// the first the point is past (2,382 calls of thirty programs, traced).
    fn point_clocks(&self) -> Result<f64, Stop> {
        let word = |at: u32| self.read16(at).map(|word| i32::from(word as i16));
        let (x, y, rectangle) = (self.arg16(0)? as i16, self.arg16(2)? as i16, self.arg32(4)?);
        let (left, top) = (word(rectangle)?, word(rectangle + 2)?);
        let (x, y) = (i32::from(x), i32::from(y));
        Ok(if x < left {
            336.0
        } else if y < top {
            372.0
        } else if x >= left + word(rectangle + 4)? {
            432.0
        } else if y >= top + word(rectangle + 6)? {
            490.0
        } else {
            524.0
        })
    }

    /// `FntCharsInWidth`: 720, and 338 a character that fits.
    fn fitted_clocks(&self) -> Result<f64, Stop> {
        let most = i32::from(self.read16(self.arg32(4)?)? as i16);
        let length = i32::from(self.read16(self.arg32(8)?)? as i16).max(0) as u32;
        let font = self.font()?;
        let (mut clocks, mut x) = (720.0, 0);
        for c in self.text(self.arg32(0)?, Some(length))? {
            x += super::font::width(font, c);
            if matches!(c, 0 | b'\n') || x > most {
                break;
            }
            clocks += 338.0;
        }
        Ok(clocks)
    }

    /// `FrmCopyLabel`: the object found and the text copied, and on a form
    /// drawn, a label drawn.
    fn label_clocks(&mut self) -> Result<f64, Stop> {
        let form = self.form_arg()?;
        let index = self.object_index(form, self.arg16(4)?)?;
        let text = self.string(self.arg32(6)?)?;
        let mut clocks = 2_900.0 + 1_083.0 * f64::from(index) + 30.0 * f64::from(text.len() as u32);
        if let (LABEL, at) = self.object(form, index)?
            && self.read16(form + ATTR)? & VISIBLE != 0
            && self.read16(at + 6)? & USABLE != 0
        {
            let ([left, top, ..], _) = self.window_rectangles(form)?;
            let place = (i32::from(self.read16(at + 2)? as i16), i32::from(self.read16(at + 4)? as i16));
            clocks += 2_620.0 + 25.0 * f64::from(text.len() as u32);
            clocks += self.text_shown(self.byte(at + 8)?, &text, place, (left, top))?;
        }
        Ok(clocks)
    }

    /// `FrmSetTitle` and `FrmCopyTitle`: the objects looked through, and on
    /// a form drawn, the new title drawn as `FrmDrawForm` draws one.
    fn title_clocks(&mut self) -> Result<f64, Stop> {
        let form = self.form_arg()?;
        let mut clocks = 430.0 * f64::from(self.object_count(form)?);
        if self.read16(form + ATTR)? & VISIBLE != 0 {
            let text = self.string(self.arg32(4)?)?;
            let ([left, top, ..], _) = self.window_rectangles(form)?;
            clocks += 30_700.0 + self.text_shown(TITLE_FONT, &text, (3, 2), (left, top))?;
        }
        Ok(clocks)
    }

    /// `FrmDeleteForm`: 7,200 and 360 an object, and the text of its
    /// fields freed (28 calls of 13 programs, within 1,000 but for a table's
    /// or a list's).
    pub(super) fn deleted_clocks(&self, form: u32) -> Result<f64, Stop> {
        let mut clocks = 7_200.0;
        for index in 0..self.object_count(form)? {
            clocks += 360.0;
            if let (super::forms::FIELD, at) = self.object(form, index)? {
                clocks += if self.read32(at + HANDLE)? != 0 { TEXT_FREED } else { NO_TEXT };
                clocks += if self.read32(at + super::fields::LINES)? != 0 { LINES_FREED } else { 0.0 };
            }
        }
        Ok(clocks)
    }

    /// `StrPrintF` and `StrVPrintF`: 950, 136 a plain character, and each
    /// conversion by what it makes: a number's digit a division, more of a
    /// long; of `%x`, a shift; of `%s`, a character copied (624 calls of a
    /// program, half within 190; case:trapcost36, within a tick of 500, the
    /// `%s` and `%x` told apart only by their sum).
    pub(super) fn printed_clocks(plain: usize, conversions: &[(u8, bool, usize)]) -> f64 {
        let count = |n: usize| f64::from(u32::try_from(n).unwrap_or(u32::MAX));
        let made = |&(conversion, long, length): &(u8, bool, usize)| match (conversion, long) {
            (b's' | b'c', _) => 1_000.0 + 136.0 * count(length),
            (b'x' | b'X', _) => 2_520.0 + 470.0 * count(length),
            (_, true) => 1_770.0 + 1_053.0 * count(length),
            (_, false) => 2_520.0 + 790.0 * count(length),
        };
        950.0 + 136.0 * count(plain) + conversions.iter().map(made).sum::<f64>()
    }
}
