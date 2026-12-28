//! Forms made in memory as a `tFRM` resource holds one, for the dialogs the
//! system makes itself: an alert's.

use super::{
    ATTR, BUTTON, DEFAULT_BUTTON, ENABLED, FOCUS, FORM_FIELDS, FORM_ID, HELP, LEFT_ANCHOR, MODAL, NO_ID, OBJECT_COUNT,
    SAVE_BEHIND, USABLE, WINDOW_FLAGS,
};

/// A window's frame's type.
const WINDOW_FRAME: u32 = 0x1E;
/// `dialogFrame`: corners of three, two wide.
const DIALOG_FRAME: u16 = 0x0302;
/// Among a control's attributes, `standardButtonFrame`.
const STANDARD_FRAME: u16 = 0x0100;

/// Words as they are in memory.
pub(in super::super) fn words(words: &[u16]) -> Vec<u8> {
    words.iter().flat_map(|word| word.to_be_bytes()).collect()
}

/// A string as it is in memory, its end, and the byte that makes it even.
pub(in super::super) fn text_of(text: &[u8]) -> Vec<u8> {
    let mut text = [text, &[0]].concat();
    text.resize(text.len().next_multiple_of(2), 0);
    text
}

/// A modal form of a dialog's frame, that keeps what is behind it: its
/// objects each a kind and what it holds, their places from the form's
/// start.
pub(in super::super) fn modal_form(
    id: u16,
    bounds: [i32; 4],
    default: u16,
    help: u16,
    objects: &[(u8, Vec<u8>)],
) -> Vec<u8> {
    let mut form = vec![0; FORM_FIELDS as usize];
    let mut put = |at: u32, word: u16| {
        form[at as usize..at as usize + 2].copy_from_slice(&word.to_be_bytes());
    };
    put(WINDOW_FLAGS, MODAL);
    for (index, value) in (0..).zip(bounds) {
        put(WINDOW_FLAGS + 2 + index * 2, value as u16);
    }
    put(WINDOW_FRAME, DIALOG_FRAME);
    put(FORM_ID, id);
    put(ATTR, USABLE | SAVE_BEHIND);
    put(FOCUS, NO_ID);
    put(DEFAULT_BUTTON, default);
    put(HELP, help);
    put(OBJECT_COUNT, objects.len() as u16);
    let mut at = FORM_FIELDS + objects.len() as u32 * 6;
    for (kind, object) in objects {
        form.extend_from_slice(&[*kind, 0]);
        form.extend_from_slice(&at.to_be_bytes());
        at += object.len() as u32;
    }
    for (_, object) in objects {
        form.extend_from_slice(object);
    }
    form
}

/// A button, its label in the standard font.
pub(in super::super) fn button_made(id: u16, [x, y, wide, tall]: [i32; 4], label: &[u8]) -> Vec<u8> {
    let attr = USABLE | ENABLED | LEFT_ANCHOR | STANDARD_FRAME;
    let mut button = words(&[id, x as u16, y as u16, wide as u16, tall as u16, 0, 0, attr]);
    button.extend_from_slice(&[BUTTON, 0, 0, 0]);
    button.extend_from_slice(&text_of(label));
    button
}
