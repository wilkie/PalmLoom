//! Menus: a form's menu bar, loaded when it is first asked for; opened by
//! the menu key, its items chosen with the pen and by command strokes; the
//! status a command stroke shows [measured: case:menus].
//!
//! An `MBAR` resource is its `MenuBarType` as it is in memory, its
//! pull-downs after it, then their items, then the text, every pointer an
//! offset; and the pull-downs' bounds and their titles' are worked out
//! already, by the compiler. Loading it is copying it and making the
//! offsets pointers, so a program that reads the structure finds what it
//! would: its windows, the menu and item that are current, whether it is
//! showing and whether a command is waiting.
//!
//! Its windows are named by the structure in the probe, not by where they
//! are: where the reference puts them is its heap's doing.

// The traps answer alike, some never failing.
#![allow(clippy::unnecessary_wraps)]

use super::events::{EVENT, WAKE_BY};
use super::fatal;
use super::font::Ink;
use super::frame_clocks::{erase_clocks, invert_clocks, popup_frame_clocks};
use super::memory::DYNAMIC;
use super::window::Mode;
use super::{Answer, Engine, Stop, fault};

// `MenuBarType`.
const BAR_WIN: u32 = 0;
const BITS_BEHIND: u32 = 4;
const SAVED_ACTIVE: u32 = 8;
/// The bits behind the status shown, none nought.
const STATUS_BITS: u32 = 12;
const ATTR: u32 = 16;
const CUR_MENU: u32 = 18;
/// `noMenuSelection`: no pull-down current.
const NO_MENU: u16 = 0xFFFF;
const CUR_ITEM: u32 = 20;
/// The tick the status was shown at.
const STATUS_TICK: u32 = 22;
const NUM_MENUS: u32 = 26;
const MENUS: u32 = 28;
const BAR_SIZE: u32 = 32;
const VISIBLE: u16 = 0x8000;
const COMMAND_PENDING: u16 = 0x4000;
/// The insertion point was enabled when it opened.
const INSERTION: u16 = 0x2000;

// `MenuPullDownType`, and `MenuItemType`.
const PULL_DOWN: u32 = 34;
const MENU_WIN: u32 = 0;
const BOUNDS: u32 = 4;
const PULL_DOWN_BITS: u32 = 12;
const TITLE_BOUNDS: u32 = 16;
const TITLE: u32 = 24;
const ITEM_COUNT: u32 = 28;
const ITEMS: u32 = 30;
const ITEM: u32 = 8;

/// `FormType`'s menu's resource id.
const FORM_MENU: u32 = 0x3C;

/// `popupFrame`: corners of two, a shadow of one, one wide.
const POPUP_FRAME: u16 = 0x0205;
/// The bar, across the display under its frame [measured:
/// case:menus#menu key].
const BAR_BOUNDS: [i32; 4] = [1, 1, 157, 12];

const NIL: u16 = 0;
const KEY_DOWN: u16 = 4;
const PEN_DOWN: u16 = 1;
const MENU_EVENT: u16 = 21;
const VCHR_MENU: u16 = 0x0105;
const VCHR_COMMAND: u16 = 0x0106;

const STANDARD: u8 = 0;
const BOLD: u8 = 1;
/// The bold font's command stroke, before a shortcut's letter.
const COMMAND_STROKE: u8 = 0x9D;
/// The status a command stroke shows, bottom left.
const COMMAND_TEXT: &[u8] = b"Command:";
const STATUS_AT: (i32, i32) = (1, 147);
/// Fourteen rows, the saved bits' corner.
const STATUS_BITS_AT: (i32, i32) = (0, 146);

/// What the engine keeps of menus.
#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub(super) struct Menus {
    /// The active menu bar's structure, once loaded.
    bar: u32,
    /// The tick the status goes at, waited for by a dialog.
    status_until: Option<u32>,
    /// The menu to be loaded when next asked for in place of the active
    /// form's, by its resource's id, none nought: `MenuSetActiveMenu`'s of
    /// nil, and `MenuSetActiveMenuRscID`'s.
    set: Option<u16>,
}

/// How long the status shows, waited for with nothing else coming:
/// "Command:" a second and a half, a shortcut's item 0.9 [measured:
/// case:graffiticommand, its traces: `WinRestoreBits` in `MenuHandleEvent`
/// 1.49 and 1.50 seconds after "Command:" was drawn, 0.89 after New Memo].
/// Its time out by a stroke begun before it, not measured; the stroke is
/// taken.
const COMMAND_TICKS: u32 = 150;
const ITEM_TICKS: u32 = 90;

impl Engine {
    fn bar_attr(&self, bar: u32) -> Result<u16, Stop> {
        self.read16(bar + ATTR)
    }

    fn set_bar_attr(&mut self, bar: u32, bit: u16, on: bool) -> Answer {
        let attr = self.bar_attr(bar)?;
        self.write16(bar + ATTR, if on { attr | bit } else { attr & !bit })
    }

    fn pull_down(&self, bar: u32, index: u16) -> Result<u32, Stop> {
        Ok(self.read32(bar + MENUS)? + u32::from(index) * PULL_DOWN)
    }

    fn menu_count(&self, bar: u32) -> Result<u16, Stop> {
        self.read16(bar + NUM_MENUS)
    }

    fn item_count(&self, pull_down: u32) -> Result<u16, Stop> {
        Ok(self.read16(pull_down + ITEM_COUNT)? & 0x7FFF)
    }

    /// An item of a pull-down: its ID, its command key, its text. The byte
    /// after the key, the bit that hides one from Palm OS 3.5 on, is not
    /// looked at [read out: Palm III ROM 3.0 +$42000 to +$43C00; measured:
    /// case:unrun4#hidden].
    fn item(&self, pull_down: u32, index: u16) -> Result<u32, Stop> {
        Ok(self.read32(pull_down + ITEMS)? + u32::from(index) * ITEM)
    }

    /// The active form's menu, loaded where it is not yet: none where the
    /// form has none.
    fn menu_bar(&mut self) -> Result<Option<u32>, Stop> {
        if self.menus.bar != 0 {
            return Ok(Some(self.menus.bar));
        }
        let form = self.forms.active;
        let id = match self.menus.set {
            Some(0) => return Ok(None),
            Some(id) => id,
            None if form == 0 => return Ok(None),
            None => self.read16(form + FORM_MENU)?,
        };
        let bar = self.load_menu(id)?;
        if let Some(bar) = bar {
            self.menus.bar = bar;
        }
        Ok(bar)
    }

    /// A menu bar loaded from its resource, made a structure in memory:
    /// none where there is no such resource. A chunk of the dynamic heap,
    /// locked, the program's [read out: Palm III ROM 3.0 +$48F88; measured:
    /// case:menucalls].
    fn load_menu(&mut self, id: u16) -> Result<Option<u32>, Stop> {
        self.own_info()?;
        let Some(resource) = self.any_resource(*b"MBAR", id) else {
            return Ok(None);
        };
        let Some(handle) = self.new_handle(DYNAMIC, resource.len() as u32)? else {
            // As a form's [read out: +$48F88].
            return fatal("MemoryMgrNew.c", 3970, "Invalid handle");
        };
        let bar = self.lock_handle(handle)?;
        self.write(bar, &resource)?;
        // The resource found, then 21,800 and 33 a byte (65 loads of 87 to
        // 651 bytes, traced, within 1,500).
        let found = self.found_cost(0xA05F, *b"MBAR", id);
        self.menu_spends(found + 21_800.0 + 33.0 * f64::from(u32::try_from(resource.len()).unwrap_or(u32::MAX)));
        // The pull-downs follow the bar: what the resource has for where
        // they are is nought from PilRC and, from the ROM's compiler, a
        // pointer of its own machine (Memo Pad's 1000 has 0913341C).
        let menus = bar + BAR_SIZE;
        self.write32(bar + MENUS, menus)?;
        for index in 0..self.menu_count(bar)? {
            let pull_down = menus + u32::from(index) * PULL_DOWN;
            self.write32(pull_down + TITLE, bar + self.read32(pull_down + TITLE)?)?;
            self.write32(pull_down + ITEMS, bar + self.read32(pull_down + ITEMS)?)?;
            for item in 0..self.item_count(pull_down)? {
                let at = self.item(pull_down, item)?;
                self.write32(at + 4, bar + self.read32(at + 4)?)?;
            }
        }
        Ok(Some(bar))
    }

    /// `MenuBarType *MenuInit(UInt16 resourceId)`: the menu loaded as a
    /// form's is, none current, not showing, and not made the active menu
    /// [measured: case:menuinit].
    pub(super) fn menu_init(&mut self) -> Answer {
        let id = self.arg16(0)?;
        let Some(bar) = self.load_menu(id)? else {
            // Fatal on the device [read out: Palm III ROM 3.0 +$48F5A].
            return fault(format!("MenuInit of menu {id}: no such menu"));
        };
        self.cpu.registers.a[0] = bar;
        Ok(())
    }

    /// `void MenuDispose(MenuBarType *menuP)`: one showing, the active one
    /// or not, gone from the screen, its pull-down's bits put back and then
    /// the bar's, whatever has been drawn since; the insertion point as it
    /// was when it opened; its status gone; its windows deleted, none
    /// active where one of them was; and its memory freed. The active menu
    /// is as it was, this one even [read out: Palm III ROM 3.0 +$4348A;
    /// measured: case:menuwhile, case:menucalls].
    pub(super) fn menu_dispose(&mut self) -> Answer {
        let bar = self.arg32(0)?;
        if bar == 0 { Ok(()) } else { self.dispose_of(bar) }
    }

    fn dispose_of(&mut self, bar: u32) -> Answer {
        let showing = self.bar_attr(bar)? & VISIBLE != 0;
        let mut windows = Vec::new();
        for index in 0..self.menu_count(bar)? {
            windows.push(self.read32(self.pull_down(bar, index)? + MENU_WIN)?);
        }
        windows.push(self.read32(bar + BAR_WIN)?);
        windows.retain(|&window| window != 0);
        let was = self.draw;
        if showing {
            let current = self.read16(bar + CUR_MENU)?;
            if current != NO_MENU {
                let pull_down = self.pull_down(bar, current)?;
                self.uncover_pull_down(pull_down)?;
            }
            self.restore_bits(self.read32(bar + BITS_BEHIND)?, Self::bar_corner())?;
            let insertion = self.bar_attr(bar)? & INSERTION != 0;
            self.insertion_enable(insertion)?;
        }
        self.erase_status_of(bar)?;
        for &window in &windows {
            self.forget_window(window)?;
        }
        self.draw = if windows.contains(&was) { self.display } else { was };
        if windows.contains(&self.events.active) {
            self.set_active_window(0);
        }
        self.free(bar, "a menu disposed of")
    }

    /// Whether the active form's menu has been made.
    pub(super) fn menu_made(&self) -> bool {
        self.menus.bar != 0
    }

    /// Whether the active menu is showing.
    pub(super) fn menu_showing(&self) -> Result<bool, Stop> {
        let bar = self.menus.bar;
        Ok(bar != 0 && self.bar_attr(bar)? & VISIBLE != 0)
    }

    /// The active form's menu let go of, as `FrmDeleteForm` lets go of it
    /// with `MenuDispose`: showing, its pull-down's bits put back and then
    /// the bar's, over whatever the form's erasing left [measured:
    /// case:memomenu#after, Memo Pad stopped with its Options open]. A status shown for it goes too, the bits under it
    /// back before a dialog its item opens is drawn [measured:
    /// case:statusdialog].
    pub(super) fn dispose_menu(&mut self) -> Answer {
        let bar = std::mem::take(&mut self.menus.bar);
        if bar == 0 {
            return Ok(());
        }
        self.menus.status_until = None;
        self.erase_status_of(bar)?;
        if self.bar_attr(bar)? & VISIBLE != 0 {
            self.close_menu_disposed(bar)?;
        }
        self.free(bar, "a form's menu let go of")
    }

    /// `void FrmSetMenu(FormType *formP, UInt16 menuRscID)`: the form's
    /// menu another; of the active form, its menu let go of, to be loaded
    /// again when next asked for [measured: case:hotsync#menu, HotSync's
    /// Options].
    pub(super) fn frm_set_menu(&mut self) -> Answer {
        let (form, id) = (self.arg32(0)?, self.arg16(4)?);
        self.write16(form + FORM_MENU, id)?;
        if form == self.forms.active {
            self.dispose_menu()?;
            self.form_menu_due();
        }
        Ok(())
    }

    /// `MenuBarType *MenuSetActiveMenu(MenuBarType *menuP)`: the menu
    /// given made the active one, and the one active before answered. Nil
    /// given, no menu is active, and the menu key opens none, the active
    /// form's menu not loaded again [measured: case:menusetactive#after
    /// nil]; a menu given, the key opens it [measured:
    /// case:menusetactive#after own]. One showing is left on the screen,
    /// and the menu key opens the other over it [read out: Palm III ROM
    /// 3.0 +$435B4; measured: case:menuwhile#set].
    pub(super) fn menu_set_active_menu(&mut self) -> Answer {
        let menu = self.arg32(0)?;
        let was = self.menus.bar;
        self.menus.bar = menu;
        self.menus.set = (menu == 0).then_some(0);
        self.cpu.registers.a[0] = was;
        Ok(())
    }

    /// `void MenuSetActiveMenuRscID(UInt16 resourceId)`: no menu active,
    /// and that one loaded when next asked for [read out: Palm III ROM 3.0
    /// +$435E4; measured: case:latemenu]; one showing left on the screen
    /// [measured: case:menuwhile#resource].
    pub(super) fn menu_set_active_menu_rsc_id(&mut self) -> Answer {
        self.menus.bar = 0;
        self.menus.set = Some(self.arg16(0)?);
        Ok(())
    }

    /// A form made active, its menu loaded when next asked for, whatever
    /// `MenuSetActiveMenu` set before.
    pub(super) fn form_menu_due(&mut self) {
        self.menus.set = None;
    }

    /// Whether the active form has a menu, or one is set in its place, not
    /// loaded yet.
    pub(super) fn menu_to_load(&self) -> Result<bool, Stop> {
        Ok(match self.menus.set {
            Some(id) => id != 0,
            None => self.forms.active != 0 && self.read16(self.forms.active + FORM_MENU)? != 0,
        })
    }

    /// Whether a menu is the current one.
    pub(super) fn menu_current(&self) -> bool {
        self.menus.bar != 0
    }

    /// `MenuBarType *MenuGetActiveMenu(void)`: nil until a form's menu is
    /// first asked for [measured: case:menus#open].
    pub(super) fn menu_get_active_menu(&mut self) -> Answer {
        self.cpu.registers.a[0] = self.menus.bar;
        Ok(())
    }

    // --- drawing ------------------------------------------------------

    fn rect(&self, at: u32) -> Result<[i32; 4], Stop> {
        let (l, t, w, h) = self.plain_rectangle(at)?;
        Ok([l, t, w, h])
    }

    /// A window for a menu: the bits behind it and its frame saved, it
    /// erased and framed. The bar's frame and shadow are erased too. A
    /// pull-down's erasing is of its bounds, and from the row under its top
    /// to the row under its shadow, a column past its frame and shadow each
    /// side: the bar's line and shadow above it left [measured:
    /// case:menus#menu key, the form's title under the bar;
    /// case:memomenu#Options, Memo Pad's list under it;
    /// case:memoclip#launch, its memo under the Record menu].
    fn open_menu_window(&mut self, bounds: [i32; 4], whole: bool) -> Result<(u32, u32), Stop> {
        let mut framed = Self::frames_rectangle(POPUP_FRAME, bounds);
        // The bar's a row more, under its shadow [read out: +$436A0;
        // measured: case:calcmenurow].
        framed[3] += 1;
        let window = self.new_window(bounds, POPUP_FRAME)?;
        let saved = self.save_bits(if whole {
            framed
        } else {
            Self::behind_pull_down(bounds)
        })?;
        if whole {
            self.erase_on_display(framed)?;
        } else {
            let [left, top, width, height] = bounds;
            let was = self.draw;
            self.draw = self.display;
            self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
            self.rectangle_in_draw([left - 2, top + 1, width + 5, height + 2], 0, Mode::Erase)?;
            self.draw = was;
        }
        self.draw_frame_of(window)?;
        // Past saving what is behind: the bar's 21,300 and a pull-down's
        // 25,200, erased and framed (156 and 177 opened by 90 programs,
        // each step of them the same clocks in all, traced).
        let own = if whole { 21_300.0 } else { 25_200.0 };
        let (erased, framed) = (if whole { framed } else { bounds }, bounds);
        let size = |[_, _, width, height]: [i32; 4]| (f64::from(width), f64::from(height));
        let ((wide, high), (width, height)) = (size(erased), size(framed));
        self.menu_spends(own + erase_clocks(wide, high) + popup_frame_clocks(width, height));
        Ok((window, saved))
    }

    /// Clocks a menu costs the device.
    fn menu_spends(&mut self, clocks: f64) {
        self.cpu.cycles += clocks as u64;
    }

    /// A menu's text drawn, and what it costs with its part of the loop
    /// over them, 500.
    fn menu_text(&mut self, text: &[u8], (x, y): (i32, i32)) -> Answer {
        let ([left, top, _, _], _) = self.window_rectangles(self.draw)?;
        let clocks = self.text_shown(BOLD, text, (x, y), (left, top))?;
        self.menu_spends(500.0 + clocks);
        self.draw_text(BOLD, text, (x, y), Ink::Paint)
    }

    /// What is saved behind a pull-down: its frame and shadow, and a
    /// column and row more all round but at the right and the bottom, the
    /// bar's last row the first, put back when it goes [read out: Palm III
    /// ROM 3.0 +$42C2A to +$42C42; measured: case:memomenu#after,
    /// case:menucalls].
    fn behind_pull_down([left, top, width, height]: [i32; 4]) -> [i32; 4] {
        [left - 2, top - 2, width + 5, height + 5]
    }

    /// The bar opened, and its current pull-down; they the draw window,
    /// and the active one by the next event's [measured: case:menus#menu
    /// key; case:menudraw#bar, the form's active until then].
    /// The insertion point taken away while it shows, and put back as it
    /// closes [read out: +$4362C, +$42FAA].
    fn open_menu(&mut self, bar: u32) -> Answer {
        let insertion = self.inspt.enabled;
        self.set_bar_attr(bar, INSERTION, insertion)?;
        self.insertion_enable(false)?;
        let (window, saved) = self.open_menu_window(BAR_BOUNDS, true)?;
        self.write32(bar + BAR_WIN, window)?;
        self.write32(bar + BITS_BEHIND, saved)?;
        self.write32(bar + SAVED_ACTIVE, self.events.active)?;
        let was = self.draw;
        self.draw = window;
        self.draw_titles(bar)?;
        self.draw = was;
        self.set_bar_attr(bar, VISIBLE, true)?;
        let current = self.read16(bar + CUR_MENU)?;
        // The bar alone, its pull-down closed by its title before
        // [measured: case:datemenus#reopened].
        if current == NO_MENU {
            let window = self.read32(bar + BAR_WIN)?;
            self.activate_later(window);
            self.draw = window;
            return Ok(());
        }
        self.open_pull_down(bar, current)?;
        let pull_down = self.read32(self.pull_down(bar, current)? + MENU_WIN)?;
        self.activate_later(pull_down);
        self.draw = pull_down;
        self.invert_chosen(bar, current)
    }

    /// The bar's titles, in the window drawn in: each in the bold font,
    /// four in from its place.
    fn draw_titles(&mut self, bar: u32) -> Answer {
        for index in 0..self.menu_count(bar)? {
            let pull_down = self.pull_down(bar, index)?;
            let [left, top, _, _] = self.rect(pull_down + TITLE_BOUNDS)?;
            let title = self.string(self.read32(pull_down + TITLE)?)?;
            self.menu_text(&title, (left + 4, top))?;
        }
        Ok(())
    }

    /// `void MenuDrawMenu(MenuBarType *menuP)`: the menu opened as the menu
    /// key opens it, on the pull-down it was left on. One showing: its
    /// frame and titles drawn again where they are, nothing under them
    /// erased, and so its pull-down, where one shows, whose title, already
    /// inverted, is so again but for its letters' cells [read out: +$43610;
    /// measured: case:menudraw, case:menuwhile#again].
    pub(super) fn menu_draw_menu(&mut self) -> Answer {
        let bar = self.arg32(0)?;
        if self.bar_attr(bar)? & VISIBLE == 0 {
            return self.open_menu(bar);
        }
        let window = self.read32(bar + BAR_WIN)?;
        self.draw_frame_of(window)?;
        self.draw = window;
        self.draw_titles(bar)?;
        let insertion = self.inspt.enabled;
        self.set_bar_attr(bar, INSERTION, insertion)?;
        self.insertion_enable(false)?;
        self.write32(bar + SAVED_ACTIVE, self.events.active)?;
        let current = self.read16(bar + CUR_MENU)?;
        if current == NO_MENU {
            self.activate_later(window);
        } else {
            let pull_down = self.pull_down(bar, current)?;
            self.invert_title(bar, pull_down)?;
            let window = self.read32(pull_down + MENU_WIN)?;
            self.draw_frame_of(window)?;
            self.draw_items(pull_down, window)?;
            self.draw = window;
            self.invert_chosen(bar, current)?;
            self.activate_later(window);
        }
        Ok(())
    }

    /// The item chosen last, where the menu opens again on its pull-down:
    /// its line inverted [measured: case:memoundo3#menu, Undo;
    /// case:memoundo3#again, Select All].
    fn invert_chosen(&mut self, bar: u32, current: u16) -> Answer {
        let chosen = self.read16(bar + CUR_ITEM)?;
        self.invert_item(self.pull_down(bar, current)?, chosen)
    }

    /// An item's line of a pull-down open inverted, in its window; of
    /// none, or a separator, nothing [read out: +$42AF4].
    fn invert_item(&mut self, pull_down: u32, chosen: u16) -> Answer {
        if chosen == NO_ITEM || chosen == SEPARATOR {
            return Ok(());
        }
        let [_, _, width, _] = self.rect(pull_down + BOUNDS)?;
        let line = Self::measured(STANDARD, b"")?.1;
        let mut y = 0;
        for item in 0..self.item_count(pull_down)? {
            let at = self.item(pull_down, item)?;
            if item == chosen {
                self.menu_spends(400.0 + invert_clocks(0, f64::from(width), f64::from(line)));
                let was = self.draw;
                self.draw = self.read32(pull_down + MENU_WIN)?;
                let done = self.rectangle_in_draw([0, y, width, line], 0, Mode::Invert);
                self.draw = was;
                return done;
            }
            y += if self.string(self.read32(at + 4)?)? == b"-" { 5 } else { line };
        }
        Ok(())
    }

    /// A pull-down drawn: its items in the bold font, a separator a dotted line across five
    /// rows, a shortcut the bold font's command stroke and its letter at
    /// the right; and its title inverted in the bar
    /// [measured: case:menus#menu key, case:menus#Options].
    fn open_pull_down(&mut self, bar: u32, index: u16) -> Answer {
        let pull_down = self.pull_down(bar, index)?;
        // Its title first: the row of the bar saved with what is behind
        // has it inverted.
        self.invert_title(bar, pull_down)?;
        let bounds = self.rect(pull_down + BOUNDS)?;
        let (window, saved) = self.open_menu_window(bounds, false)?;
        self.write32(pull_down + MENU_WIN, window)?;
        self.write32(pull_down + PULL_DOWN_BITS, saved)?;
        self.draw_items(pull_down, window)
    }

    /// A pull-down's title in the bar, inverted.
    fn invert_title(&mut self, bar: u32, pull_down: u32) -> Answer {
        let was = self.draw;
        self.draw = self.read32(bar + BAR_WIN)?;
        let title = self.rect(pull_down + TITLE_BOUNDS)?;
        self.rectangle_in_draw(title, 0, Mode::Invert)?;
        self.menu_spends(400.0 + invert_clocks(title[0], f64::from(title[2]), f64::from(title[3])));
        self.draw = was;
        Ok(())
    }

    /// A pull-down's items, in its window.
    fn draw_items(&mut self, pull_down: u32, window: u32) -> Answer {
        let bounds @ [_, _, width, _] = self.rect(pull_down + BOUNDS)?;
        let was = self.draw;
        self.draw = window;
        // The shortcuts' letters in a column as far in from the right as
        // the widest of them and two more, the stroke its width before
        // them [measured: case:menus#menu key, U X S at 9 in;
        // case:memomenu#Options, F R at 10 in].
        let mut widest = 0;
        for item in 0..self.item_count(pull_down)? {
            let command = self.byte(self.item(pull_down, item)? + 2)?;
            if command != 0 {
                widest = widest.max(Self::measured(BOLD, &[command])?.0);
            }
        }
        let letter_x = width - widest - 2;
        let stroke_x = letter_x - Self::measured(BOLD, &[COMMAND_STROKE])?.0;
        let mut y = 0;
        for item in 0..self.item_count(pull_down)? {
            let at = self.item(pull_down, item)?;
            // Its shortcut's width.
            self.menu_spends(720.0);
            let text = self.string(self.read32(at + 4)?)?;
            if text == b"-" {
                // Its dots on the display's even columns, whichever its row
                // and wherever the pull-down is [measured: case:menus#menu
                // key, its row 24, and case:findmenu#menu, its row 57, both
                // at an even column; case:memoclip#launch, at an odd one].
                let gray = Mode::Gray { from: (bounds[0], y + 2) };
                self.rectangle_in_draw([0, y + 2, width, 1], 0, gray)?;
                self.menu_spends(8_200.0);
                y += 5;
                continue;
            }
            self.menu_text(&text, (3, y))?;
            let command = self.byte(at + 2)?;
            if command != 0 {
                self.menu_text(&[COMMAND_STROKE], (stroke_x, y))?;
                self.menu_text(&[command], (letter_x, y))?;
            }
            y += Self::measured(STANDARD, b"")?.1;
        }
        self.draw = was;
        Ok(())
    }

    /// A pull-down gone, the bits behind it back, and its title no longer
    /// inverted.
    fn close_pull_down(&mut self, bar: u32, index: u16) -> Answer {
        let pull_down = self.pull_down(bar, index)?;
        let window = self.read32(pull_down + MENU_WIN)?;
        if window == 0 {
            return Ok(());
        }
        self.uncover_pull_down(pull_down)?;
        self.forget_window(window)?;
        self.write32(pull_down + MENU_WIN, 0)?;
        // Past putting back what was behind, and the title turned back
        // below, which the device does not do with the bar going too (29
        // closed by a tap, traced).
        self.menu_spends(2_800.0);
        self.invert_title(bar, pull_down)
    }

    /// The bits behind a pull-down put back.
    fn uncover_pull_down(&mut self, pull_down: u32) -> Answer {
        let bounds = self.rect(pull_down + BOUNDS)?;
        let [left, top, _, _] = Self::behind_pull_down(bounds);
        self.restore_bits(self.read32(pull_down + PULL_DOWN_BITS)?, (left, top))
    }

    /// Where the bits behind the bar go back.
    fn bar_corner() -> (i32, i32) {
        let [left, top, _, _] = Self::frames_rectangle(POPUP_FRAME, BAR_BOUNDS);
        (left, top)
    }

    /// The menu gone: the bits behind it back, and the window that was
    /// active before it active again and drawn in.
    pub(super) fn close_menu(&mut self, bar: u32) -> Answer {
        self.take_down(bar)?;
        // One drawn again while it showed saved its own, gone now: none,
        // where the device draws in the memory it had.
        let mut saved = self.read32(bar + SAVED_ACTIVE)?;
        if !self.window_exists(saved) {
            saved = 0;
        }
        // Its own enter not given yet: it goes active no more, the events
        // of both changes still to come.
        if let Some(opened) = self.events.activating.take_if(|&mut opened| opened != saved) {
            self.events.active = opened;
        }
        let active = self.events.active;
        if active != saved {
            self.change_window(active, saved, None);
        }
        self.draw = if saved == 0 { self.display } else { saved };
        let insertion = self.bar_attr(bar)? & INSERTION != 0;
        self.insertion_enable(insertion)
    }

    /// A menu showing disposed of: its bar's and pull-down's windows
    /// deleted, one of them the active one, and none made active in its
    /// place, nor drawn in [read out: +$4348A to +$43584, +$4A75C,
    /// +$4A768; measured: case:flowzoo#16 popup, #20 set menu].
    fn close_menu_disposed(&mut self, bar: u32) -> Answer {
        let mut windows = vec![self.read32(bar + BAR_WIN)?];
        let current = self.read16(bar + CUR_MENU)?;
        if current != NO_MENU {
            let pull_down = self.pull_down(bar, current)?;
            windows.push(self.read32(pull_down + MENU_WIN)?);
        }
        // Its enter not given yet, as it goes when its item is chosen.
        if self.events.activating.is_some() || !windows.contains(&self.events.active) {
            return self.close_menu(bar);
        }
        let was = self.draw;
        self.take_down(bar)?;
        self.draw = if windows.contains(&was) { self.display } else { was };
        self.set_active_window(0);
        let insertion = self.bar_attr(bar)? & INSERTION != 0;
        self.insertion_enable(insertion)
    }

    /// A menu showing taken from the screen, its pull-down first.
    fn take_down(&mut self, bar: u32) -> Answer {
        let current = self.read16(bar + CUR_MENU)?;
        if current != NO_MENU {
            self.close_pull_down(bar, current)?;
        }
        let window = self.read32(bar + BAR_WIN)?;
        self.restore_bits(self.read32(bar + BITS_BEHIND)?, Self::bar_corner())?;
        self.forget_window(window)?;
        self.write32(bar + BAR_WIN, 0)?;
        // Past putting back what was behind (some 200 bars closed by a tap,
        // traced, the most within 300).
        self.menu_spends(11_720.0);
        self.set_bar_attr(bar, VISIBLE, false)
    }

    /// The status a command stroke shows: its text, bold, white in a black
    /// box at the bottom left, three wider than it; the bits behind it
    /// saved [measured: case:menus#command stroke, case:menus#x after it].
    fn show_status(&mut self, bar: u32, text: &[u8], ticks: u32) -> Answer {
        self.write32(bar + STATUS_TICK, self.events.ticks)?;
        self.menus.status_until = Some(self.events.ticks + ticks);
        // `EvtGetEvent` waits no longer [read out: +$42882].
        self.write32(WAKE_BY, self.events.ticks + ticks)?;
        self.erase_status_of(bar)?;
        let (wide, _) = Self::measured(BOLD, text)?;
        let (left, top) = STATUS_AT;
        let bounds = [left, top, wide + 3, 13];
        // The insertion point turned off where the status is over it, and
        // not on again as the status goes [read out: +$428E2; measured:
        // case:addrcommandcursor].
        if self.insertion_under([left - 1, top - 1, wide + 4, 14]) {
            self.insertion_enable(false)?;
        }
        // Erased first from the column left of it and the row above it, to
        // its right edge, and saved as wide [measured: case:graffiticommand#command, the
        // buttons' tops under it erased; its trace: `WinSaveBits` of 55 by
        // 14 for "Command:", 59 for New Memo, then `WinEraseRectangle`].
        let saved = self.save_bits([left - 1, top - 1, wide + 4, 14])?;
        self.write32(bar + STATUS_BITS, saved)?;
        let was = self.draw;
        self.draw = self.display;
        // Its corners kept, rounded as the box is [measured:
        // case:findcommand#command, the Find dialog's frame left there;
        // case:calccommand#command, over the Calculator's keys].
        self.rectangle_in_draw([left - 1, top - 1, wide + 4, 14], 3, Mode::Erase)?;
        self.rectangle_in_draw(bounds, 3, Mode::Draw)?;
        self.draw_text(BOLD, text, (left + 2, top + 1), Ink::PaintInverted)?;
        self.draw = was;
        Ok(())
    }

    /// `void MenuEraseStatus(MenuBarType *menuP)`: a menu's status taken
    /// away, or for nil the active menu's [read out: +$429B8; measured:
    /// case:menucalls].
    pub(super) fn menu_erase_status(&mut self) -> Answer {
        match self.arg32(0)? {
            0 => self.erase_status(),
            bar => self.erase_status_of(bar),
        }
    }

    /// The active menu's status taken away.
    pub(super) fn erase_status(&mut self) -> Answer {
        self.menus.status_until = None;
        if self.menus.bar == 0 { Ok(()) } else { self.erase_status_of(self.menus.bar) }
    }

    /// Of an odd address, as The Decision Maker gives `MenuEraseStatus` 1,
    /// an address error [measured: case:corpus/deciderkeys].
    fn erase_status_of(&mut self, bar: u32) -> Answer {
        if bar & 1 != 0 {
            return Err(Stop::Fatal { file: "", line: 0, message: "Fatal Exception" });
        }
        let saved = self.read32(bar + STATUS_BITS)?;
        if saved != 0 {
            self.restore_bits(saved, STATUS_BITS_AT)?;
            self.write32(bar + STATUS_BITS, 0)?;
        }
        Ok(())
    }

    /// The command stroke in a dialog with a field: "Command:" shown as
    /// over a form, going as it does, and its menu's shortcut waited for,
    /// where it has one [measured: case:findcommand#command, #timeout;
    /// case:findshortcut].
    ///
    /// Nothing in one with no menu, as an alert [measured:
    /// case:alertcommand].
    pub(super) fn show_command(&mut self) -> Answer {
        let Some(bar) = self.menu_bar()? else {
            return Ok(());
        };
        self.set_bar_attr(bar, COMMAND_PENDING, true)?;
        self.show_status(bar, COMMAND_TEXT, COMMAND_TICKS)
    }

    /// Whether a dialog's command stroke waits for its letter; an item
    /// shown after one waits for none.
    pub(super) fn command_waits(&self) -> Result<bool, Stop> {
        let bar = self.menus.bar;
        Ok(bar != 0 && self.read32(bar + STATUS_BITS)? != 0 && self.bar_attr(bar)? & COMMAND_PENDING != 0)
    }

    /// The letter after a dialog's command stroke: its menu's item, its
    /// name shown as over a form [measured: case:findshortcut]; or the
    /// status taken away and none.
    pub(super) fn dialog_shortcut(&mut self, letter: u16) -> Result<Option<u16>, Stop> {
        self.take_status()?;
        let Some(bar) = self.menu_bar()? else {
            return Ok(None);
        };
        let Some((_, _, item)) = self.shortcut(bar, letter)? else {
            return Ok(None);
        };
        let text = self.string(self.read32(item + 4)?)?;
        self.show_status(bar, &text, ITEM_TICKS)?;
        self.read16(item).map(Some)
    }

    /// The status shown taken away, and a command waited for no longer.
    pub(super) fn take_status(&mut self) -> Answer {
        self.status_timed_out()
    }

    /// The tick the status shown goes at, if one is shown.
    pub(super) fn status_until(&self) -> Option<u32> {
        self.menus.status_until
    }

    /// The status's time out: taken away, and a command waited for no
    /// longer.
    pub(super) fn status_timed_out(&mut self) -> Answer {
        let bar = self.menus.bar;
        if bar != 0 {
            self.set_bar_attr(bar, COMMAND_PENDING, false)?;
        }
        self.erase_status()
    }

    // --- events -------------------------------------------------------

    fn queue_menu_event(&mut self, id: u16) -> Answer {
        let mut event = [0; EVENT];
        event[..2].copy_from_slice(&MENU_EVENT.to_be_bytes());
        event[8..10].copy_from_slice(&id.to_be_bytes());
        self.enqueue(event)
    }

    /// The item whose shortcut a letter is, either case: its pull-down,
    /// index and id.
    fn shortcut(&self, bar: u32, letter: u16) -> Result<Option<(u16, u16, u32)>, Stop> {
        let upper = |c: u16| {
            if (0x61..=0x7A).contains(&c) {
                c - 0x20
            } else {
                c
            }
        };
        for index in 0..self.menu_count(bar)? {
            let pull_down = self.pull_down(bar, index)?;
            for item in 0..self.item_count(pull_down)? {
                let at = self.item(pull_down, item)?;
                let command = u16::from(self.byte(at + 2)?);
                if command != 0 && upper(command) == upper(letter) {
                    return Ok(Some((index, item, at)));
                }
            }
        }
        Ok(None)
    }

    /// `Boolean MenuHandleEvent(MenuBarType *menuP, EventType *event,
    /// UInt16 *error)` [measured: case:menus]:
    ///
    /// - The menu key opens the form's menu, loading it the first time.
    /// - The command stroke shows "Command:" and waits for a letter: a
    ///   shortcut's queues its item's `menuEvent` and shows the item;
    ///   another takes the status away. A letter with the command key's
    ///   modifier and no stroke before it is not handled.
    /// - With the menu open, the pen down on a title opens its pull-down
    ///   and makes the bar active again; on an item, chooses it, closing
    ///   the menu and queueing its `menuEvent`; elsewhere, closes it.
    pub(super) fn menu_handle_event(&mut self) -> Answer {
        let (given, event) = (self.arg32(0)?, self.arg32(4)?);
        let error = self.arg32(8)?;
        // No error first, handled or not, or no menu [read out: +$4377E;
        // measured: case:menucalls].
        if error != 0 {
            self.write16(error, 0)?;
        }
        let handled = self.menu_event(given, event)?;
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }

    /// A menu given is the one handled, though it is not made the active
    /// menu [measured: case:menuinit]; none given, the active one, the
    /// form's loaded for the menu key or the command stroke alone [read
    /// out: +$43780 to +$437BA].
    fn menu_event(&mut self, given: u32, event: u32) -> Result<bool, Stop> {
        let kind = self.read16(event)?;
        let chr = if kind == KEY_DOWN { self.read16(event + 8)? } else { 0 };
        let bar = if given != 0 {
            given
        } else if chr == VCHR_MENU || chr == VCHR_COMMAND {
            self.menu_bar()?.unwrap_or(0)
        } else {
            self.menus.bar
        };
        if bar == 0 {
            return Ok(false);
        }
        match kind {
            KEY_DOWN => self.menu_key(bar, chr),
            PEN_DOWN => self.menu_pen_down(bar, event),
            NIL => {
                self.menu_nil(bar)?;
                Ok(false)
            }
            _ => Ok(false),
        }
    }

    /// Nothing come: the status gone when it has shown its time, a second
    /// and a half waiting for a letter, else 0.9, "Command:" waited for no
    /// longer [read out: +$43914 to +$43956; measured: case:menucalls].
    fn menu_nil(&mut self, bar: u32) -> Answer {
        let since = self.events.ticks.wrapping_sub(self.read32(bar + STATUS_TICK)?);
        let pending = self.bar_attr(bar)? & COMMAND_PENDING != 0;
        if since < if pending { COMMAND_TICKS } else { ITEM_TICKS } {
            return Ok(());
        }
        self.set_bar_attr(bar, COMMAND_PENDING, false)?;
        self.status_gone(bar)
    }

    /// A menu's status taken away, waited for no longer where it is the
    /// active one's.
    fn status_gone(&mut self, bar: u32) -> Answer {
        if bar == self.menus.bar {
            self.menus.status_until = None;
        }
        self.erase_status_of(bar)
    }

    fn menu_key(&mut self, bar: u32, chr: u16) -> Result<bool, Stop> {
        let attr = self.bar_attr(bar)?;
        // With it open, closed [read out: +$43876; measured:
        // case:menudrag#key].
        if chr == VCHR_MENU {
            if attr & VISIBLE == 0 {
                self.open_menu(bar)?;
            } else {
                self.close_menu(bar)?;
            }
            return Ok(true);
        }
        // Any other key with the menu open: the menu closed, the bits
        // behind it back, and the key left to the program [read out:
        // +$43888; measured: case:menukey, Memo Pad's list's i making a new
        // memo; case:menuback#erased, a backspace; case:menukeys#linefeed,
        // #right; case:menupage, the scroll buttons].
        if attr & VISIBLE != 0 {
            self.close_menu(bar)?;
            return Ok(false);
        }
        // The command character, as the command stroke makes it, with no
        // modifier [measured: case:graffitishifts].
        if chr == VCHR_COMMAND {
            self.set_bar_attr(bar, COMMAND_PENDING, true)?;
            self.show_status(bar, COMMAND_TEXT, COMMAND_TICKS)?;
            return Ok(true);
        }
        if attr & COMMAND_PENDING == 0 {
            return Ok(false);
        }
        self.set_bar_attr(bar, COMMAND_PENDING, false)?;
        self.status_gone(bar)?;
        if let Some((_, _, item)) = self.shortcut(bar, chr)? {
            self.queue_menu_event(self.read16(item)?)?;
            let text = self.string(self.read32(item + 4)?)?;
            self.show_status(bar, &text, ITEM_TICKS)?;
        }
        Ok(true)
    }

    /// The pen down with a menu not showing: a command waited for no
    /// longer and the status gone, the pen left to the form [measured:
    /// case:graffiticommand#tapped]. Showing, the menu's: in the bar's
    /// window or the pull-down's as they take it, and elsewhere the menu
    /// closed and the status gone, a command still waited for [read out:
    /// +$437D2 to +$4384C; measured: case:addrcommandmenu,
    /// case:addrcommandmenu2].
    fn menu_pen_down(&mut self, bar: u32, event: u32) -> Result<bool, Stop> {
        if self.bar_attr(bar)? & VISIBLE == 0 {
            self.set_bar_attr(bar, COMMAND_PENDING, false)?;
            self.status_gone(bar)?;
            return Ok(false);
        }
        let (left, top) = self.active_origin()?;
        let point = (
            i32::from(self.read16(event + 4)? as i16) + i32::from(left),
            i32::from(self.read16(event + 6)? as i16) + i32::from(top),
        );
        self.menu_pen(bar, point)?;
        Ok(true)
    }

    /// A key a dialog takes, a character, its menu showing: closed first,
    /// the key left to the dialog's field [measured: case:findmenu#typed].
    pub(super) fn menu_left_by_key(&mut self) -> Answer {
        if self.menu_showing()? {
            self.close_menu(self.menus.bar)?;
        }
        Ok(())
    }

    /// A tap on the display that the active form's menu takes: on the
    /// silkscreen's Menu, it opened where the form has one; with it open,
    /// any above the silkscreen, and Menu again closes it, its key
    /// `MenuHandleEvent`'s as over a form. The button's key comes as the
    /// pen is lifted from it, and the menu opens or closes then [measured:
    /// case:corpus/kbmenuother, its trace].
    pub(super) fn menu_tapped(&mut self, (x, y): (i16, i16)) -> Result<bool, Stop> {
        let on_menu = super::system::on_menu(x, y);
        if self.menu_showing()? {
            if on_menu {
                self.menu_button_lifted()?;
                self.close_menu(self.menus.bar)?;
            } else {
                self.menu_pen(self.menus.bar, (i32::from(x), i32::from(y)))?;
            }
            return Ok(true);
        }
        if !on_menu {
            return Ok(false);
        }
        let Some(bar) = self.menu_bar()? else {
            return Ok(false);
        };
        self.menu_button_lifted()?;
        self.open_menu(bar)?;
        Ok(true)
    }

    /// The pen followed till it is lifted from the silkscreen's Menu, the
    /// pictures due before then taken.
    fn menu_button_lifted(&mut self) -> Answer {
        if let Some(until) = self.pen_until() {
            self.pictures_taken(Some(until.saturating_sub(1)))?;
        }
        self.track_pen();
        Ok(())
    }

    /// The title of the bar at a point in it.
    fn title_at(&self, bar: u32, (x, y): (i32, i32)) -> Result<u16, Stop> {
        for index in 0..self.menu_count(bar)? {
            let title = self.rect(self.pull_down(bar, index)? + TITLE_BOUNDS)?;
            if inside(title, (x - BAR_BOUNDS[0], y)) {
                return Ok(index);
            }
        }
        Ok(NO_MENU)
    }

    /// What of a pull-down is at a row of the display.
    fn menu_item_at(&self, pull_down: u32, y: i32) -> Result<u16, Stop> {
        let line = Self::measured(STANDARD, b"")?.1;
        let mut row = self.rect(pull_down + BOUNDS)?[1];
        for item in 0..self.item_count(pull_down)? {
            let at = self.item(pull_down, item)?;
            let separator = self.string(self.read32(at + 4)?)? == b"-";
            row += if separator { 5 } else { line };
            if y < row {
                return Ok(if separator { SEPARATOR } else { item });
            }
        }
        Ok(NO_ITEM)
    }

    /// The pull-down open closed, if one is, and another opened, if any.
    fn change_pull_down(&mut self, bar: u32, to: u16) -> Answer {
        let current = self.read16(bar + CUR_MENU)?;
        if current != NO_MENU {
            self.close_pull_down(bar, current)?;
            self.menu_spends(TITLE_BACK);
        }
        self.write16(bar + CUR_MENU, to)?;
        self.write16(bar + CUR_ITEM, 0xFFFF)?;
        if to == NO_MENU { Ok(()) } else { self.open_pull_down(bar, to) }
    }

    /// The pen down with a pull-down open: outside it and the bar, the menu
    /// closes; with none open, it stays [measured: case:corpus/bmeterkeys]. On the bar,
    /// the title under the pen has its pull-down open, on none no
    /// pull-down is, and off the bar down from the title the pen is the
    /// pull-down's; lifted on the title whose pull-down was open as it went
    /// down, that closed. On the pull-down, the item under the pen is
    /// chosen as it is lifted, on a separator nothing, and off it the
    /// pull-down closed and the bar left; above it, the pen is the bar's
    /// [read out: +$430B0, +$43262; measured: case:menus, case:datemenus,
    /// case:mailmenus#bar, case:menudrag].
    fn menu_pen(&mut self, bar: u32, point: (i32, i32)) -> Answer {
        let mut current = self.read16(bar + CUR_MENU)?;
        // The bar left alone is the active window, and the pen is its
        // wherever it goes down: the menu stays [read out: +$437EA]. So it
        // is with a pull-down still open that the pen came up from.
        let alone = self.events.active == self.read32(bar + BAR_WIN)?;
        let mut on_bar = alone || inside(BAR_BOUNDS, point);
        if !on_bar {
            let on_pull_down =
                current != NO_MENU && inside(self.rect(self.pull_down(bar, current)? + BOUNDS)?, point);
            if !on_pull_down {
                // The item chosen last still the one [measured:
                // case:menudraw#outside].
                self.close_menu(bar)?;
                return self.status_gone(bar);
            }
        }
        let mut samples = self.drag_timed();
        samples.insert(0, (self.events.ticks, point));
        // Come to late, the pen lifted, and other taps made since: it is
        // found where the last was, and if that is off the menu, nothing is
        // chosen [read out: +$43130; measured: case:corpus/alphashwkeys].
        let since = samples.len();
        samples.extend(self.tap_since().map(|((x, y), _)| (self.events.ticks, (i32::from(x), i32::from(y)))));
        // The item under the pen, shown inverted: at first the one chosen
        // last [read out: +$430DC to +$43198; measured:
        // case:corpus/heldcalc].
        let mut under = self.read16(bar + CUR_ITEM)?;
        // Whether the pull-down open is the one that was as the pen went
        // down on its title.
        let mut kept = on_bar && current != NO_MENU;
        // Whether one was open before, and opened as it was followed.
        let (had, mut opened) = (current != NO_MENU, false);
        for (index, (tick, (x, y))) in samples.into_iter().enumerate() {
            let lifted = index >= since;
            if on_bar {
                if lifted && inside(BAR_BOUNDS, (x, y)) {
                    break;
                }
                let within = inside(BAR_BOUNDS, (x, y));
                let title = self.title_at(bar, (x, 1))?;
                if within || current == NO_MENU || title != current || y - BAR_BOUNDS[1] < 12 {
                    let to = if within { title } else { NO_MENU };
                    if to != current {
                        self.held_to(tick)?;
                        self.change_pull_down(bar, to)?;
                        (current, kept) = (to, false);
                        opened |= to != NO_MENU;
                    }
                    continue;
                }
                // The pull-down's from here on, and what of it the pen is on.
                if lifted {
                    return self.crossed_lifted(bar, current, (x, y));
                }
                (on_bar, under) = (false, self.read16(bar + CUR_ITEM)?);
            }
            let pull_down = self.pull_down(bar, current)?;
            let bounds = self.rect(pull_down + BOUNDS)?;
            if lifted && inside(bounds, (x, y)) {
                break;
            }
            let to = if inside(bounds, (x, y)) { self.menu_item_at(pull_down, y)? } else { NO_ITEM };
            if to != under {
                self.held_to(tick)?;
                self.invert_item(pull_down, under)?;
                self.invert_item(pull_down, to)?;
                self.write16(bar + CUR_ITEM, to)?;
                under = to;
            }
            if y - bounds[1] < -1 {
                if lifted {
                    return self.crossed_up_lifted(bar, (x - bounds[0], y - bounds[1]));
                }
                self.held_to(tick)?;
                self.change_pull_down(bar, NO_MENU)?;
                (current, kept, on_bar) = (NO_MENU, false, true);
            }
        }
        if let Some(until) = self.pen_until() {
            self.pictures_taken(Some(until.saturating_sub(1)))?;
        }
        if on_bar {
            // Followed until it is lifted [measured:
            // case:corpus/alcalckeys2, its trace].
            self.track_pen();
            // The title of the pull-down open: it closed, the bar left, and
            // none current, so that the menu opens again without one
            // [measured: case:datemenus#title, #reopened].
            if kept {
                self.change_pull_down(bar, NO_MENU)?;
            }
            // The bar the active window already, the pen gone down in it
            // from its pull-down, and none made active since: an enter
            // alone, and of none closed either, nothing [read out: Palm III
            // ROM 3.0 +$4A3E4; measured: case:tapzoo to case:tapzoo4].
            let window = self.read32(bar + BAR_WIN)?;
            if !opened && self.events.active == window {
                if had {
                    self.enter_alone(window);
                }
                self.draw = window;
                return Ok(());
            }
            return self.bar_active(bar);
        }
        let item = match under {
            // None chosen, the line the item it is on, minus two [read out:
            // +$4302C, +$43180; measured: case:menucalls2].
            SEPARATOR => return self.write16(bar + CUR_ITEM, SEPARATOR),
            NO_ITEM => {
                self.change_pull_down(bar, NO_MENU)?;
                return self.bar_active(bar);
            }
            item => item,
        };
        self.write16(bar + CUR_ITEM, item)?;
        let at = self.item(self.pull_down(bar, current)?, item)?;
        // The pen followed until it is lifted before the menu closes
        // (memoclip's Paste: `RctPtInRectangle` each sample until it lifts,
        // then the menu's event and its window taken away: traced).
        self.track_pen();
        self.menu_spends(TITLE_BACK + 3_200.0);
        self.close_menu(bar)?;
        self.queue_menu_event(self.read16(at)?)
    }

    /// A title handled with the pen lifted already and found below it, a
    /// tap since on its pull-down or anywhere under: the pull-down made
    /// active, and a pen event queued for it there, which it takes as the
    /// pen put down [read out: Palm III ROM 3.0 +$433C6; measured:
    /// case:latesilk; case:corpus/sigmakeys, traced].
    fn crossed_lifted(&mut self, bar: u32, title: u16, (x, y): (i32, i32)) -> Answer {
        let mut event = [0; EVENT];
        event[..2].copy_from_slice(&super::forms::PEN_DOWN_EVENT.to_be_bytes());
        event[2] = 1;
        event[4..6].copy_from_slice(&(x as i16).to_be_bytes());
        event[6..8].copy_from_slice(&(y as i16).to_be_bytes());
        self.enqueue(event)?;
        let window = self.read32(self.pull_down(bar, title)? + MENU_WIN)?;
        self.change_window(self.events.active, window, None);
        self.draw = window;
        Ok(())
    }

    /// A pull-down's item handled with the pen lifted already and found
    /// above it, a tap since on the bar: the bar made active, and a pen
    /// event queued for it, its point still the pull-down's [read out: Palm
    /// III ROM 3.0 +$431A4; measured: case:busyzoo4#9 menu].
    fn crossed_up_lifted(&mut self, bar: u32, (x, y): (i32, i32)) -> Answer {
        let mut event = [0; EVENT];
        event[..2].copy_from_slice(&super::forms::PEN_DOWN_EVENT.to_be_bytes());
        event[2] = 1;
        event[4..6].copy_from_slice(&(x as i16).to_be_bytes());
        event[6..8].copy_from_slice(&(y as i16).to_be_bytes());
        self.enqueue(event)?;
        self.write16(bar + CUR_ITEM, NO_ITEM)?;
        self.bar_active(bar)
    }

    fn bar_active(&mut self, bar: u32) -> Answer {
        let window = self.read32(bar + BAR_WIN)?;
        self.change_window(self.events.active, window, None);
        self.draw = window;
        Ok(())
    }
}

/// What a pull-down closed under the pen costs past one closed with the
/// bar: its title turned back and the bar made the active window. One
/// chosen from has its event queued too (200 of 60 programs, traced).
const TITLE_BACK: f64 = 8_100.0;
/// What the pen is on of a pull-down, where that is none of its items.
const NO_ITEM: u16 = 0xFFFF;
const SEPARATOR: u16 = 0xFFFE;

fn inside([left, top, width, height]: [i32; 4], (x, y): (i32, i32)) -> bool {
    (left..left + width).contains(&x) && (top..top + height).contains(&y)
}
