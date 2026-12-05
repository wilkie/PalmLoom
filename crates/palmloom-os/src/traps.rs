//! How a system call is written, and the table of those kept.
//!
//! A call is two words in the program's code:
//!
//! ```text
//! TRAP  #15          ; $4E4F
//! DC.W  $A0xx        ; the selector: which routine
//! ```
//!
//! The ROM's handler reads the selector, looks the routine up in a table in
//! RAM, and jumps to it; the routine returns past the selector. `PalmLoom`
//! keeps the table in the guest's memory too, since `SysGetTrapAddress` and
//! `SysSetTrapAddress` are how system extensions patch the OS.
//!
//! The numbers here are the documented ones. Which selectors a ROM has, and
//! where its table is, is the survey's to say (`oracle/README.md`,
//! "Surveys").

/// The instruction every system call begins with.
pub const TRAP_15: u16 = 0x4E4F;
/// The first system selector.
pub const SYSTEM_BASE: u16 = 0xA000;
/// The first shared-library selector: the call's first argument is the
/// library's reference number, and the routine is in that library's table.
pub const LIBRARY_BASE: u16 = 0xA800;

/// What a selector word asks for.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Call {
    /// A routine of the system's, by its place in the trap table.
    System(u16),
    /// A routine of a shared library's, by its place in the library's table.
    Library(u16),
}

/// Decodes the word after `TRAP #15`; `None` where it is no selector.
pub fn decode(selector: u16) -> Option<Call> {
    match selector {
        LIBRARY_BASE..=0xAFFF => Some(Call::Library(selector - LIBRARY_BASE)),
        SYSTEM_BASE..=0xA7FF => Some(Call::System(selector - SYSTEM_BASE)),
        _ => None,
    }
}

/// A trap `PalmLoom` answers.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Kept {
    pub selector: u16,
    pub name: &'static str,
    /// Bytes of arguments on the stack. The caller removes them (C's
    /// convention), so this is only for reading them.
    pub argument_bytes: u16,
    /// Whether only a stub answers: the call returns, and does nothing.
    pub stub: bool,
}

const fn kept_trap(selector: u16, name: &'static str, argument_bytes: u16) -> Kept {
    Kept {
        selector,
        name,
        argument_bytes,
        stub: false,
    }
}

/// The traps kept: `MacLoom`'s `KEPT`, `WinLoom`'s `kept.rs`, in order of
/// selector. Held to the survey of the real ROM's trap table
/// (`tests/conformance.rs`), so that none is kept that the reference lacks.
pub const KEPT: &[Kept] = &[
    kept_trap(0xA007, "MemNumHeaps", 2),
    kept_trap(0xA00C, "MemHeapSize", 2),
    kept_trap(0xA012, "MemChunkFree", 4),
    kept_trap(0xA013, "MemPtrNew", 4),
    kept_trap(0xA014, "MemPtrRecoverHandle", 4),
    kept_trap(0xA016, "MemPtrSize", 4),
    kept_trap(0xA018, "MemPtrHeapID", 4),
    kept_trap(0xA01C, "MemPtrResize", 8),
    kept_trap(0xA01E, "MemHandleNew", 4),
    kept_trap(0xA01F, "MemHandleLockCount", 4),
    kept_trap(0xA020, "MemHandleToLocalID", 4),
    kept_trap(0xA021, "MemHandleLock", 4),
    kept_trap(0xA022, "MemHandleUnlock", 4),
    kept_trap(0xA023, "MemLocalIDToGlobal", 6),
    kept_trap(0xA026, "MemMove", 12),
    kept_trap(0xA027, "MemSet", 10),
    kept_trap(0xA02B, "MemHandleFree", 4),
    kept_trap(0xA02D, "MemHandleSize", 4),
    kept_trap(0xA02F, "MemHandleHeapID", 4),
    kept_trap(0xA030, "MemHandleDataStorage", 4),
    kept_trap(0xA033, "MemHandleResize", 8),
    kept_trap(0xA035, "MemPtrUnlock", 4),
    kept_trap(0xA036, "MemLocalIDToLockedPtr", 6),
    kept_trap(0xA03A, "MemNumCards", 0),
    kept_trap(0xA03E, "MemHeapDynamic", 2),
    kept_trap(0xA041, "DmCreateDatabase", 16),
    kept_trap(0xA042, "DmDeleteDatabase", 6),
    kept_trap(0xA045, "DmFindDatabase", 6),
    kept_trap(0xA046, "DmDatabaseInfo", 50),
    kept_trap(0xA047, "DmSetDatabaseInfo", 50),
    kept_trap(0xA049, "DmOpenDatabase", 8),
    kept_trap(0xA04A, "DmCloseDatabase", 4),
    kept_trap(0xA04C, "DmOpenDatabaseInfo", 24),
    kept_trap(0xA04E, "DmGetLastErr", 0),
    kept_trap(0xA04F, "DmNumRecords", 4),
    kept_trap(0xA050, "DmRecordInfo", 18),
    kept_trap(0xA051, "DmSetRecordInfo", 14),
    kept_trap(0xA052, "DmAttachRecord", 16),
    kept_trap(0xA053, "DmDetachRecord", 10),
    kept_trap(0xA054, "DmMoveRecord", 8),
    kept_trap(0xA055, "DmNewRecord", 12),
    kept_trap(0xA056, "DmRemoveRecord", 6),
    kept_trap(0xA057, "DmDeleteRecord", 6),
    kept_trap(0xA058, "DmArchiveRecord", 6),
    kept_trap(0xA059, "DmNewHandle", 8),
    kept_trap(0xA05B, "DmQueryRecord", 6),
    kept_trap(0xA05C, "DmGetRecord", 6),
    kept_trap(0xA05D, "DmResizeRecord", 10),
    kept_trap(0xA05E, "DmReleaseRecord", 8),
    kept_trap(0xA05F, "DmGetResource", 6),
    kept_trap(0xA060, "DmGet1Resource", 6),
    kept_trap(0xA061, "DmReleaseResource", 4),
    kept_trap(0xA070, "DmQueryNextInCategory", 10),
    kept_trap(0xA071, "DmNumRecordsInCategory", 6),
    kept_trap(0xA072, "DmPositionInCategory", 8),
    kept_trap(0xA073, "DmSeekRecordInCategory", 14),
    kept_trap(0xA075, "DmOpenDatabaseByTypeCreator", 10),
    kept_trap(0xA076, "DmWrite", 16),
    kept_trap(0xA077, "DmStrCopy", 12),
    kept_trap(0xA078, "DmGetNextDatabaseByTypeCreator", 24),
    kept_trap(0xA079, "DmWriteCheck", 12),
    kept_trap(0xA07B, "DmFindRecordByID", 12),
    kept_trap(0xA07E, "DmSet", 14),
    kept_trap(0xA08E, "SysAppLaunch", 18),
    kept_trap(0xA08F, "SysAppStartup", 12),
    kept_trap(0xA090, "SysAppExit", 12),
    kept_trap(0xA093, "SysGetTrapAddress", 2),
    kept_trap(0xA0A9, "SysHandleEvent", 4),
    kept_trap(0xA0AC, "SysCurAppDatabase", 8),
    kept_trap(0xA0C5, "StrCopy", 8),
    kept_trap(0xA0C6, "StrCat", 8),
    kept_trap(0xA0C7, "StrLen", 4),
    kept_trap(0xA0C8, "StrCompare", 8),
    kept_trap(0xA0C9, "StrIToA", 8),
    kept_trap(0xA0CA, "StrCaselessCompare", 8),
    kept_trap(0xA0CB, "StrIToH", 8),
    kept_trap(0xA0CC, "StrChr", 6),
    kept_trap(0xA0CD, "StrStr", 8),
    kept_trap(0xA0CE, "StrAToI", 4),
    kept_trap(0xA0CF, "StrToLower", 8),
    kept_trap(0xA0F5, "TimGetSeconds", 0),
    kept_trap(0xA0F7, "TimGetTicks", 0),
    kept_trap(0xA0FC, "TimSecondsToDateTime", 8),
    kept_trap(0xA0FD, "TimDateTimeToSeconds", 4),
    kept_trap(0xA0FE, "TimAdjust", 8),
    kept_trap(0xA104, "CategoryGetName", 10),
    kept_trap(0xA108, "CategorySetTriggerLabel", 8),
    kept_trap(0xA111, "CtlGetValue", 4),
    kept_trap(0xA112, "CtlSetValue", 6),
    kept_trap(0xA113, "CtlGetLabel", 4),
    kept_trap(0xA114, "CtlSetLabel", 8),
    kept_trap(0xA117, "CtlSetEnabled", 6),
    kept_trap(0xA118, "CtlSetUsable", 6),
    kept_trap(0xA119, "CtlEnabled", 4),
    kept_trap(0xA11B, "EvtAddEventToQueue", 4),
    kept_trap(0xA11C, "EvtCopyEvent", 8),
    kept_trap(0xA11D, "EvtGetEvent", 8),
    kept_trap(0xA11E, "EvtGetPen", 12),
    kept_trap(0xA122, "EvtGetPenBtnList", 4),
    kept_trap(0xA124, "EvtPenQueueSize", 0),
    kept_trap(0xA12B, "EvtKeyQueueSize", 0),
    kept_trap(0xA12C, "EvtFlushKeyQueue", 0),
    kept_trap(0xA12D, "EvtEnqueueKey", 6),
    kept_trap(0xA131, "EvtKeyQueueEmpty", 0),
    kept_trap(0xA135, "FldDrawField", 4),
    kept_trap(0xA136, "FldEraseField", 4),
    kept_trap(0xA137, "FldFreeMemory", 4),
    kept_trap(0xA139, "FldGetTextPtr", 4),
    kept_trap(0xA13A, "FldGetSelection", 12),
    kept_trap(0xA13B, "FldHandleEvent", 8),
    kept_trap(0xA13F, "FldSetText", 12),
    kept_trap(0xA140, "FldGetFont", 4),
    kept_trap(0xA141, "FldSetFont", 6),
    kept_trap(0xA142, "FldSetSelection", 8),
    kept_trap(0xA143, "FldGrabFocus", 4),
    kept_trap(0xA144, "FldReleaseFocus", 4),
    kept_trap(0xA145, "FldGetInsPtPosition", 4),
    kept_trap(0xA146, "FldSetInsPtPosition", 6),
    kept_trap(0xA147, "FldSetScrollPosition", 6),
    kept_trap(0xA148, "FldGetScrollPosition", 4),
    kept_trap(0xA149, "FldGetTextHeight", 4),
    kept_trap(0xA14A, "FldGetTextAllocatedSize", 4),
    kept_trap(0xA14B, "FldGetTextLength", 4),
    kept_trap(0xA14C, "FldScrollField", 8),
    kept_trap(0xA14D, "FldScrollable", 6),
    kept_trap(0xA14E, "FldGetVisibleLines", 4),
    kept_trap(0xA14F, "FldGetAttributes", 8),
    kept_trap(0xA150, "FldSetAttributes", 8),
    kept_trap(0xA152, "FldCalcFieldHeight", 6),
    kept_trap(0xA153, "FldGetTextHandle", 4),
    kept_trap(0xA154, "FldCompactText", 4),
    kept_trap(0xA155, "FldDirty", 4),
    kept_trap(0xA156, "FldWordWrap", 6),
    kept_trap(0xA158, "FldSetTextHandle", 8),
    kept_trap(0xA159, "FldSetTextPtr", 8),
    kept_trap(0xA15A, "FldGetMaxChars", 4),
    kept_trap(0xA15D, "FldInsert", 10),
    kept_trap(0xA15E, "FldDelete", 8),
    kept_trap(0xA160, "FldSetDirty", 6),
    kept_trap(0xA163, "FntGetFont", 0),
    kept_trap(0xA164, "FntSetFont", 2),
    kept_trap(0xA165, "FntGetFontPtr", 0),
    kept_trap(0xA166, "FntBaseLine", 0),
    kept_trap(0xA167, "FntCharHeight", 0),
    kept_trap(0xA168, "FntLineHeight", 0),
    kept_trap(0xA169, "FntAverageCharWidth", 0),
    kept_trap(0xA16A, "FntCharWidth", 2),
    kept_trap(0xA16B, "FntCharsWidth", 6),
    kept_trap(0xA16C, "FntDescenderHeight", 0),
    kept_trap(0xA16D, "FntCharsInWidth", 16),
    kept_trap(0xA16E, "FntLineWidth", 6),
    kept_trap(0xA16F, "FrmInitForm", 2),
    kept_trap(0xA170, "FrmDeleteForm", 4),
    kept_trap(0xA171, "FrmDrawForm", 4),
    kept_trap(0xA172, "FrmEraseForm", 4),
    kept_trap(0xA173, "FrmGetActiveForm", 0),
    kept_trap(0xA174, "FrmSetActiveForm", 4),
    kept_trap(0xA175, "FrmGetActiveFormID", 0),
    kept_trap(0xA178, "FrmGetFocus", 4),
    kept_trap(0xA179, "FrmSetFocus", 6),
    kept_trap(0xA17A, "FrmHandleEvent", 8),
    kept_trap(0xA17B, "FrmGetFormBounds", 8),
    kept_trap(0xA17C, "FrmGetWindowHandle", 4),
    kept_trap(0xA17D, "FrmGetFormId", 4),
    kept_trap(0xA17E, "FrmGetFormPtr", 2),
    kept_trap(0xA17F, "FrmGetNumberOfObjects", 4),
    kept_trap(0xA180, "FrmGetObjectIndex", 6),
    kept_trap(0xA181, "FrmGetObjectId", 6),
    kept_trap(0xA182, "FrmGetObjectType", 6),
    kept_trap(0xA183, "FrmGetObjectPtr", 6),
    kept_trap(0xA184, "FrmHideObject", 6),
    kept_trap(0xA185, "FrmShowObject", 6),
    kept_trap(0xA188, "FrmGetControlValue", 6),
    kept_trap(0xA189, "FrmSetControlValue", 8),
    kept_trap(0xA18A, "FrmGetControlGroupSelection", 6),
    kept_trap(0xA18B, "FrmSetControlGroupSelection", 8),
    kept_trap(0xA18F, "FrmSetCategoryLabel", 10),
    kept_trap(0xA190, "FrmGetTitle", 4),
    kept_trap(0xA191, "FrmSetTitle", 8),
    kept_trap(0xA192, "FrmAlert", 2),
    kept_trap(0xA193, "FrmDoDialog", 4),
    kept_trap(0xA194, "FrmCustomAlert", 14),
    kept_trap(0xA196, "FrmUpdateScrollers", 12),
    kept_trap(0xA197, "FrmGetFirstForm", 0),
    kept_trap(0xA198, "FrmVisible", 4),
    kept_trap(0xA199, "FrmGetObjectBounds", 10),
    kept_trap(0xA19A, "FrmCopyTitle", 8),
    kept_trap(0xA19B, "FrmGotoForm", 2),
    kept_trap(0xA19C, "FrmPopupForm", 2),
    kept_trap(0xA19D, "FrmUpdateForm", 4),
    kept_trap(0xA19E, "FrmReturnToForm", 2),
    kept_trap(0xA19F, "FrmSetEventHandler", 8),
    kept_trap(0xA1A0, "FrmDispatchEvent", 4),
    kept_trap(0xA1A1, "FrmCloseAllForms", 0),
    kept_trap(0xA1A2, "FrmSaveAllForms", 0),
    kept_trap(0xA1AA, "InsPtGetLocation", 8),
    kept_trap(0xA1AB, "InsPtEnable", 2),
    kept_trap(0xA1AC, "InsPtEnabled", 0),
    kept_trap(0xA1AE, "InsPtGetHeight", 0),
    kept_trap(0xA1B3, "LstGetSelection", 4),
    kept_trap(0xA1B4, "LstGetSelectionText", 6),
    kept_trap(0xA1B6, "LstSetHeight", 6),
    kept_trap(0xA1B7, "LstSetSelection", 6),
    kept_trap(0xA1B8, "LstSetListChoices", 10),
    kept_trap(0xA1BB, "LstPopupList", 4),
    kept_trap(0xA1BF, "MenuHandleEvent", 12),
    kept_trap(0xA1C2, "MenuGetActiveMenu", 0),
    kept_trap(0xA1C4, "RctSetRectangle", 12),
    kept_trap(0xA1C5, "RctCopyRectangle", 8),
    kept_trap(0xA1C6, "RctInsetRectangle", 6),
    kept_trap(0xA1C7, "RctOffsetRectangle", 8),
    kept_trap(0xA1C8, "RctPtInRectangle", 8),
    kept_trap(0xA1C9, "RctGetIntersection", 12),
    kept_trap(0xA1CA, "TblDrawTable", 4),
    kept_trap(0xA1CB, "TblEraseTable", 4),
    kept_trap(0xA1CD, "TblGetItemBounds", 12),
    kept_trap(0xA1CE, "TblSelectItem", 8),
    kept_trap(0xA1CF, "TblGetItemInt", 8),
    kept_trap(0xA1D0, "TblSetItemInt", 10),
    kept_trap(0xA1D1, "TblSetItemStyle", 10),
    kept_trap(0xA1D2, "TblUnhighlightSelection", 4),
    kept_trap(0xA1D3, "TblSetRowUsable", 8),
    kept_trap(0xA1D4, "TblGetNumberOfRows", 4),
    kept_trap(0xA1D5, "TblSetCustomDrawProcedure", 10),
    kept_trap(0xA1D7, "TblRowSelectable", 6),
    kept_trap(0xA1D8, "TblSetLoadDataProcedure", 10),
    kept_trap(0xA1D9, "TblSetSaveDataProcedure", 10),
    kept_trap(0xA1DA, "TblGetBounds", 8),
    kept_trap(0xA1DB, "TblSetRowHeight", 8),
    kept_trap(0xA1DC, "TblGetColumnWidth", 6),
    kept_trap(0xA1DD, "TblGetRowID", 6),
    kept_trap(0xA1DE, "TblSetRowID", 8),
    kept_trap(0xA1DF, "TblMarkRowInvalid", 6),
    kept_trap(0xA1E0, "TblMarkTableInvalid", 4),
    kept_trap(0xA1E1, "TblGetSelection", 12),
    kept_trap(0xA1E2, "TblInsertRow", 6),
    kept_trap(0xA1E4, "TblRowInvalid", 6),
    kept_trap(0xA1E5, "TblRedrawTable", 4),
    kept_trap(0xA1E6, "TblRowUsable", 6),
    kept_trap(0xA1E7, "TblReleaseFocus", 4),
    kept_trap(0xA1E8, "TblEditing", 4),
    kept_trap(0xA1E9, "TblGetCurrentField", 4),
    kept_trap(0xA1EA, "TblSetColumnUsable", 8),
    kept_trap(0xA1EB, "TblGetRowHeight", 6),
    kept_trap(0xA1EC, "TblSetColumnWidth", 8),
    kept_trap(0xA1ED, "TblGrabFocus", 8),
    kept_trap(0xA1EE, "TblSetItemPtr", 12),
    kept_trap(0xA1EF, "TblFindRowID", 10),
    kept_trap(0xA1F0, "TblGetLastUsableRow", 4),
    kept_trap(0xA1F1, "TblGetColumnSpacing", 6),
    kept_trap(0xA1F2, "TblFindRowData", 12),
    kept_trap(0xA1F3, "TblGetRowData", 6),
    kept_trap(0xA1F4, "TblSetRowData", 10),
    kept_trap(0xA1F5, "TblSetColumnSpacing", 8),
    kept_trap(0xA1F6, "WinCreateWindow", 14),
    kept_trap(0xA1F7, "WinCreateOffscreenWindow", 10),
    kept_trap(0xA1F8, "WinDeleteWindow", 6),
    kept_trap(0xA1FD, "WinSetDrawWindow", 4),
    kept_trap(0xA1FE, "WinGetDrawWindow", 0),
    kept_trap(0xA1FF, "WinGetActiveWindow", 0),
    kept_trap(0xA200, "WinGetDisplayWindow", 0),
    kept_trap(0xA201, "WinGetFirstWindow", 0),
    kept_trap(0xA204, "WinGetWindowFrameRect", 8),
    kept_trap(0xA205, "WinDrawWindowFrame", 0),
    kept_trap(0xA206, "WinEraseWindow", 0),
    kept_trap(0xA207, "WinSaveBits", 8),
    kept_trap(0xA208, "WinRestoreBits", 8),
    kept_trap(0xA209, "WinCopyRectangle", 18),
    kept_trap(0xA20A, "WinScrollRectangle", 12),
    kept_trap(0xA20B, "WinGetDisplayExtent", 8),
    kept_trap(0xA20C, "WinGetWindowExtent", 8),
    kept_trap(0xA20D, "WinDisplayToWindowPt", 8),
    kept_trap(0xA20E, "WinWindowToDisplayPt", 8),
    kept_trap(0xA20F, "WinGetClip", 4),
    kept_trap(0xA210, "WinSetClip", 4),
    kept_trap(0xA211, "WinResetClip", 0),
    kept_trap(0xA213, "WinDrawLine", 8),
    kept_trap(0xA214, "WinDrawGrayLine", 8),
    kept_trap(0xA215, "WinEraseLine", 8),
    kept_trap(0xA216, "WinInvertLine", 8),
    kept_trap(0xA217, "WinFillLine", 8),
    kept_trap(0xA218, "WinDrawRectangle", 6),
    kept_trap(0xA219, "WinEraseRectangle", 6),
    kept_trap(0xA21A, "WinInvertRectangle", 6),
    kept_trap(0xA21B, "WinDrawRectangleFrame", 6),
    kept_trap(0xA21C, "WinDrawGrayRectangleFrame", 6),
    kept_trap(0xA21D, "WinEraseRectangleFrame", 6),
    kept_trap(0xA21F, "WinGetFramesRectangle", 10),
    kept_trap(0xA220, "WinDrawChars", 10),
    kept_trap(0xA221, "WinEraseChars", 10),
    kept_trap(0xA222, "WinInvertChars", 10),
    kept_trap(0xA223, "WinGetPattern", 4),
    kept_trap(0xA224, "WinSetPattern", 4),
    kept_trap(0xA225, "WinSetUnderlineMode", 2),
    kept_trap(0xA226, "WinDrawBitmap", 8),
    kept_trap(0xA228, "WinGetWindowBounds", 4),
    kept_trap(0xA229, "WinFillRectangle", 6),
    kept_trap(0xA22A, "WinDrawInvertedChars", 10),
    kept_trap(0xA22C, "PrefGetPreferences", 4),
    kept_trap(0xA234, "SndPlaySystemSound", 2),
    kept_trap(0xA25F, "DayOfWeek", 6),
    kept_trap(0xA260, "DaysInMonth", 4),
    kept_trap(0xA261, "DayOfMonth", 6),
    kept_trap(0xA262, "DateDaysToDate", 8),
    kept_trap(0xA263, "DateToDays", 2),
    kept_trap(0xA264, "DateAdjust", 8),
    kept_trap(0xA265, "DateSecondsToDate", 8),
    kept_trap(0xA266, "DateToAscii", 12),
    kept_trap(0xA268, "TimeToAscii", 10),
    kept_trap(0xA27A, "FtrUnregister", 6),
    kept_trap(0xA27B, "FtrGet", 10),
    kept_trap(0xA27C, "FtrSet", 10),
    kept_trap(0xA27D, "FtrGetByIndex", 16),
    kept_trap(0xA281, "GrfSetState", 6),
    kept_trap(0xA295, "GetCharAttr", 0),
    kept_trap(0xA296, "GetCharCaselessValue", 2),
    kept_trap(0xA2A2, "KeyCurrentState", 0),
    kept_trap(0xA2B3, "SysInsertionSort", 16),
    kept_trap(0xA2B6, "SclSetScrollBar", 12),
    kept_trap(0xA2CC, "EvtEventAvail", 0),
    kept_trap(0xA2CD, "EvtSysEventAvail", 2),
    kept_trap(0xA2CE, "StrNCopy", 10),
    kept_trap(0xA2CF, "KeySetMask", 4),
    kept_trap(0xA2D1, "PrefGetPreference", 2),
    kept_trap(0xA2D3, "PrefGetAppPreferences", 16),
    kept_trap(0xA2D4, "PrefSetAppPreferences", 16),
    kept_trap(0xA2D6, "StrNCat", 10),
    kept_trap(0xA2D7, "MemCmp", 12),
    kept_trap(0xA2D8, "TblSetColumnEditIndicator", 8),
    kept_trap(0xA2D9, "FntWordWrap", 6),
    kept_trap(0xA2DA, "FldGetScrollValues", 16),
    kept_trap(0xA2E3, "FntWordWrapReverseNLines", 14),
    kept_trap(0xA2E4, "FntGetScrollValues", 16),
    kept_trap(0xA2E7, "SclGetScrollBar", 20),
    kept_trap(0xA2E8, "FldGetNumberOfBlankLines", 4),
    kept_trap(0xA2E9, "SysTicksPerSecond", 0),
    kept_trap(0xA2ED, "StrNCompare", 12),
    kept_trap(0xA2EE, "StrNCaselessCompare", 12),
    kept_trap(0xA2F2, "DmFindSortPosition", 18),
    kept_trap(0xA2F6, "EvtAddUniqueEventToQueue", 10),
    kept_trap(0xA2F9, "LocGetNumberSeparators", 10),
    kept_trap(0xA305, "FlpDispatch", 0),
    kept_trap(0xA306, "FlpEmDispatch", 0),
    kept_trap(0xA30F, "ExgRegisterData", 10),
    kept_trap(0xA31F, "TblSetItemFont", 10),
    kept_trap(0xA320, "FontSelect", 2),
    kept_trap(0xA33E, "ScrDisplayMode", 18),
];

/// The kept trap for a selector.
pub fn kept(selector: u16) -> Option<&'static Kept> {
    KEPT.iter().find(|trap| trap.selector == selector)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn selectors_decode() {
        assert_eq!(decode(0xA000), Some(Call::System(0)));
        assert_eq!(decode(0xA7FF), Some(Call::System(0x7FF)));
        assert_eq!(decode(0xA800), Some(Call::Library(0)));
        assert_eq!(decode(0xA805), Some(Call::Library(5)));
        assert_eq!(decode(0x9FFF), None);
        assert_eq!(decode(0xB000), None);
        assert_eq!(decode(TRAP_15), None);
    }

    #[test]
    fn kept_is_in_order_and_names_each_trap_once() {
        assert!(
            KEPT.windows(2)
                .all(|pair| pair[0].selector < pair[1].selector)
        );
        assert!(KEPT.iter().all(|trap| decode(trap.selector).is_some()));
        assert_eq!(kept(0xA1C4).map(|trap| trap.name), Some("RctSetRectangle"));
        assert_eq!(
            kept(SYSTEM_BASE),
            None,
            "nothing is kept that is not measured"
        );
    }
}
