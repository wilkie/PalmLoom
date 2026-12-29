//! The Encryption Manager: digests by MD4 (RFC 1320) and MD5 (RFC 1321),
//! and one block of DES (FIPS 46), each as its standard has it, and no
//! error [measured: case:encrypt].

use super::{Answer, Engine};

/// What both digests begin with.
const START: [u32; 4] = [0x6745_2301, 0xEFCD_AB89, 0x98BA_DCFE, 0x1032_5476];

const MD5_ADDED: [u32; 64] = [
    0xD76A_A478, 0xE8C7_B756, 0x2420_70DB, 0xC1BD_CEEE, 0xF57C_0FAF, 0x4787_C62A, 0xA830_4613, 0xFD46_9501,
    0x6980_98D8, 0x8B44_F7AF, 0xFFFF_5BB1, 0x895C_D7BE, 0x6B90_1122, 0xFD98_7193, 0xA679_438E, 0x49B4_0821,
    0xF61E_2562, 0xC040_B340, 0x265E_5A51, 0xE9B6_C7AA, 0xD62F_105D, 0x0244_1453, 0xD8A1_E681, 0xE7D3_FBC8,
    0x21E1_CDE6, 0xC337_07D6, 0xF4D5_0D87, 0x455A_14ED, 0xA9E3_E905, 0xFCEF_A3F8, 0x676F_02D9, 0x8D2A_4C8A,
    0xFFFA_3942, 0x8771_F681, 0x6D9D_6122, 0xFDE5_380C, 0xA4BE_EA44, 0x4BDE_CFA9, 0xF6BB_4B60, 0xBEBF_BC70,
    0x289B_7EC6, 0xEAA1_27FA, 0xD4EF_3085, 0x0488_1D05, 0xD9D4_D039, 0xE6DB_99E5, 0x1FA2_7CF8, 0xC4AC_5665,
    0xF429_2244, 0x432A_FF97, 0xAB94_23A7, 0xFC93_A039, 0x655B_59C3, 0x8F0C_CC92, 0xFFEF_F47D, 0x8584_5DD1,
    0x6FA8_7E4F, 0xFE2C_E6E0, 0xA301_4314, 0x4E08_11A1, 0xF753_7E82, 0xBD3A_F235, 0x2AD7_D2BB, 0xEB86_D391,
];
const MD5_TURNS: [[u32; 4]; 4] = [[7, 12, 17, 22], [5, 9, 14, 20], [4, 11, 16, 23], [6, 10, 15, 21]];

const MD4_ADDED: [u32; 3] = [0, 0x5A82_7999, 0x6ED9_EBA1];
const MD4_TURNS: [[u32; 4]; 3] = [[3, 7, 11, 19], [3, 5, 9, 13], [3, 9, 11, 15]];
const MD4_LAST: [usize; 16] = [0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15];

/// A step's other three words mixed: as `x` chooses, or as most of them
/// have it, or their sum without carries.
fn choose(x: u32, y: u32, z: u32) -> u32 {
    (x & y) | (!x & z)
}

fn md5_step(sum: [u32; 4], words: [u32; 16], step: usize) -> [u32; 4] {
    let [a, b, c, d] = sum;
    let (mixed, word) = match step / 16 {
        0 => (choose(b, c, d), step),
        1 => (choose(d, b, c), 5 * step + 1),
        2 => (b ^ c ^ d, 3 * step + 5),
        _ => (c ^ (b | !d), 7 * step),
    };
    let turned = a
        .wrapping_add(mixed)
        .wrapping_add(words[word % 16])
        .wrapping_add(MD5_ADDED[step])
        .rotate_left(MD5_TURNS[step / 16][step % 4]);
    [d, b.wrapping_add(turned), b, c]
}

fn md4_step(sum: [u32; 4], words: [u32; 16], step: usize) -> [u32; 4] {
    let [a, b, c, d] = sum;
    let at = step % 16;
    let (mixed, word) = match step / 16 {
        0 => (choose(b, c, d), at),
        1 => ((b & c) | (b & d) | (c & d), at % 4 * 4 + at / 4),
        _ => (b ^ c ^ d, MD4_LAST[at]),
    };
    let turned = a
        .wrapping_add(mixed)
        .wrapping_add(words[word])
        .wrapping_add(MD4_ADDED[step / 16])
        .rotate_left(MD4_TURNS[step / 16][step % 4]);
    [d, turned, b, c]
}

/// A digest of `text` by a number of steps for each 64 bytes: the text, a
/// bit set, noughts, and its length in bits.
fn digest(text: &[u8], steps: usize, step: fn([u32; 4], [u32; 16], usize) -> [u32; 4]) -> Vec<u8> {
    let mut padded = text.to_vec();
    padded.push(0x80);
    while padded.len() % 64 != 56 {
        padded.push(0);
    }
    padded.extend_from_slice(&(text.len() as u64 * 8).to_le_bytes());
    let mut sum = START;
    for block in padded.chunks_exact(64) {
        let words = std::array::from_fn(|index| {
            u32::from_le_bytes(std::array::from_fn(|byte| block[index * 4 + byte]))
        });
        let done = (0..steps).fold(sum, |sum, index| step(sum, words, index));
        sum = std::array::from_fn(|index| sum[index].wrapping_add(done[index]));
    }
    sum.iter().flat_map(|word| word.to_le_bytes()).collect()
}

const KEY_BITS: [u8; 56] = [
    57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18, 10, 2, 59, 51, 43, 35, 27, 19, 11, 3, 60, 52, 44, 36, 63,
    55, 47, 39, 31, 23, 15, 7, 62, 54, 46, 38, 30, 22, 14, 6, 61, 53, 45, 37, 29, 21, 13, 5, 28, 20, 12, 4,
];
const ROUND_KEY_BITS: [u8; 48] = [
    14, 17, 11, 24, 1, 5, 3, 28, 15, 6, 21, 10, 23, 19, 12, 4, 26, 8, 16, 7, 27, 20, 13, 2, 41, 52, 31, 37, 47, 55,
    30, 40, 51, 45, 33, 48, 44, 49, 39, 56, 34, 53, 46, 42, 50, 36, 29, 32,
];
const KEY_TURNS: [u32; 16] = [1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1];
const ROUND_BITS: [u8; 32] = [
    16, 7, 20, 21, 29, 12, 28, 17, 1, 15, 23, 26, 5, 18, 31, 10, 2, 8, 24, 14, 32, 27, 3, 9, 19, 13, 30, 6, 22, 11,
    4, 25,
];
/// The eight S-boxes, each its four rows of sixteen.
const BOXES: [[u64; 4]; 8] = [
    [0xE4D1_2FB8_3A6C_5907, 0x0F74_E2D1_A6CB_9538, 0x41E8_D62B_FC97_3A50, 0xFC82_4917_5B3E_A06D],
    [0xF18E_6B34_972D_C05A, 0x3D47_F28E_C01A_69B5, 0x0E7B_A4D1_58C6_932F, 0xD8A1_3F42_B67C_05E9],
    [0xA09E_63F5_1DC7_B428, 0xD709_346A_285E_CBF1, 0xD649_8F30_B12C_5AE7, 0x1AD0_6987_4FE3_B52C],
    [0x7DE3_069A_1285_BC4F, 0xD8B5_6F03_472C_1AE9, 0xA690_CB7D_F13E_5284, 0x3F06_A1D8_945B_C72E],
    [0x2C41_7AB6_853F_D0E9, 0xEB2C_47D1_50FA_3986, 0x421B_AD78_F9C5_630E, 0xB8C7_1E2D_6F09_A453],
    [0xC1AF_9268_0D34_E75B, 0xAF42_7C95_61DE_0B38, 0x9EF5_28C3_704A_1DB6, 0x432C_95FA_BE17_608D],
    [0x4B2E_F08D_3C97_5A61, 0xD0B7_491A_E35C_2F86, 0x14BD_C37E_AF68_0592, 0x6BD8_14A7_950F_E23C],
    [0xD284_6FB1_A93E_50C7, 0x1FD8_A374_C56B_0E92, 0x7B41_9CE2_06AD_F358, 0x21E7_4A8D_FC90_356B],
];

/// Bits of a word `wide` bits wide picked, the first its top one, 1.
fn picked(from: u64, wide: u32, bits: &[u8]) -> u64 {
    bits.iter()
        .fold(0, |word, &bit| word << 1 | (from >> (wide - u32::from(bit)) & 1))
}

/// The block's bits as the first permutation has them: of its eight bytes,
/// each even bit in turn from the last byte to the first, then each odd.
fn first_bits() -> [u8; 64] {
    std::array::from_fn(|at| {
        let (row, column) = (at as u8 / 8, at as u8 % 8);
        let bit = if row < 4 { 2 * row + 2 } else { 2 * (row - 4) + 1 };
        56 + bit - 8 * column
    })
}

/// A half of the block mixed with a round's key: each six bits, the four of
/// a nibble with one from each side, through its box.
fn mixed(half: u32, key: u64) -> u32 {
    let boxed = BOXES.iter().enumerate().fold(0, |word, (index, rows)| {
        let six = half.rotate_left(4 * index as u32 + 5) & 0x3F;
        let six = u64::from(six) ^ (key >> (42 - 6 * index) & 0x3F);
        let row = (six >> 4 & 2 | six & 1) as usize;
        word << 4 | (rows[row] >> (60 - 4 * (six >> 1 & 0xF)) & 0xF)
    });
    picked(boxed, 32, &ROUND_BITS) as u32
}

fn des(block: u64, key: u64, encrypt: bool) -> u64 {
    let chosen = picked(key, 64, &KEY_BITS);
    let (mut high, mut low) = (chosen >> 28, chosen & 0x0FFF_FFFF);
    let mut keys = KEY_TURNS.map(|turn| {
        let turned = |half: u64| (half << turn | half >> (28 - turn)) & 0x0FFF_FFFF;
        (high, low) = (turned(high), turned(low));
        picked(high << 28 | low, 56, &ROUND_KEY_BITS)
    });
    if !encrypt {
        keys.reverse();
    }
    let first = first_bits();
    let start = picked(block, 64, &first);
    let (left, right) = keys.iter().fold(((start >> 32) as u32, start as u32), |(left, right), &key| {
        (right, left ^ mixed(right, key))
    });
    let last = u64::from(right) << 32 | u64::from(left);
    // Each bit back where the first permutation took it from.
    first
        .iter()
        .enumerate()
        .fold(0, |word, (at, &bit)| word | (last >> (63 - at) & 1) << (64 - u32::from(bit)))
}

impl Engine {
    /// `Err EncDigestMD4(UInt8 *strP, UInt16 strLen, UInt8 digestP[16])`.
    pub(super) fn enc_digest_md4(&mut self) -> Answer {
        self.write_digest(48, md4_step)
    }

    /// `Err EncDigestMD5(UInt8 *strP, UInt16 strLen, UInt8 digestP[16])`.
    pub(super) fn enc_digest_md5(&mut self) -> Answer {
        self.write_digest(64, md5_step)
    }

    fn write_digest(&mut self, steps: usize, step: fn([u32; 4], [u32; 16], usize) -> [u32; 4]) -> Answer {
        let text = self.bytes(self.arg32(0)?, u32::from(self.arg16(4)?))?;
        self.write(self.arg32(6)?, &digest(&text, steps, step))?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }

    /// `Err EncDES(UInt8 *srcP, UInt8 *keyP, UInt8 *dstP, Boolean
    /// encrypt)`: eight bytes by a key of eight, their parity not looked
    /// at.
    pub(super) fn enc_des(&mut self) -> Answer {
        let [block, key] = [0, 4].map(|at| {
            let from = self.arg32(at)?;
            Ok(u64::from(self.read32(from)?) << 32 | u64::from(self.read32(from + 4)?))
        });
        let encrypt = self.byte(self.cpu.registers.sp() + 12)? != 0;
        self.write(self.arg32(8)?, &des(block?, key?, encrypt).to_be_bytes())?;
        self.cpu.registers.d[0] = 0;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::{des, digest, md4_step, md5_step};

    fn hex(bytes: &[u8]) -> String {
        bytes.iter().fold(String::new(), |text, byte| text + &format!("{byte:02x}"))
    }

    #[test]
    fn the_standards_examples() {
        assert_eq!(hex(&digest(b"abc", 48, md4_step)), "a448017aaf21d8525fc10ae87aa6729d");
        assert_eq!(hex(&digest(b"abc", 64, md5_step)), "900150983cd24fb0d6963f7d28e17f72");
        let (plain, key, coded) = (0x0123_4567_89AB_CDEF, 0x1334_5779_9BBC_DFF1, 0x85E8_1354_0F0A_B405);
        assert_eq!(des(plain, key, true), coded);
        assert_eq!(des(coded, key, false), plain);
    }
}
