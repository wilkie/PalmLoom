//! Scroll bars, as far as Memo Pad's first screen has one: with nothing to
//! scroll, not drawn [measured: case:memopad#launch]. One with something
//! to scroll is not measured yet.

use super::{Answer, Engine, Stop, fault};

const VALUE: u32 = 12;
const MIN: u32 = 14;
const MAX: u32 = 16;
const PAGE: u32 = 18;

impl Engine {
    /// `void SclSetScrollBar(ScrollBarPtr bar, Int16 value, Int16 min,
    /// Int16 max, Int16 pageSize)`.
    pub(super) fn scl_set_scroll_bar(&mut self) -> Answer {
        let bar = self.arg32(0)?;
        for (index, field) in [VALUE, MIN, MAX, PAGE].into_iter().enumerate() {
            let word = self.arg16(4 + index as u32 * 2)?;
            self.write16(bar + field, word)?;
        }
        self.check_scroll_bar(bar)
    }

    /// A scroll bar drawn: nothing, with nothing to scroll.
    pub(super) fn draw_scroll_bar(&mut self, bar: u32) -> Answer {
        self.check_scroll_bar(bar)
    }

    fn check_scroll_bar(&self, bar: u32) -> Result<(), Stop> {
        let (min, max) = (
            self.read16(bar + MIN)? as i16,
            self.read16(bar + MAX)? as i16,
        );
        if max > min {
            return fault("a scroll bar with something to scroll: not measured");
        }
        Ok(())
    }
}
