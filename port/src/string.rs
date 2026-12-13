//! The leaf `string` (port/LEAVES.md): jsmn's jsmn_parse_string, default build, answered byte for byte.

fn put(out: &mut [u8], at: &mut usize, v: u32) -> Result<(), ()> {
    let bytes = v.to_le_bytes();
    if out.len() < *at + 4 {
        return Err(());
    }
    let mut i = 0;
    while i < 4 {
        out[*at + i] = bytes[i];
        i += 1;
    }
    *at += 4;
    Ok(())
}

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    let n = input.len();
    let a = if n > 0 { input[0] as usize } else { 0 };
    let b = if n > 1 { input[1] as usize } else { 0 };
    let js: &[u8] = if n > 2 { &input[2..] } else { &[] };
    let len = js.len();
    let count = b % 4;
    let no_tokens = (b >> 2) & 1 == 1;
    let mut toknext = (b >> 3) % 4;
    let mut pos = a % (len + 1);
    let start = pos;
    // The token the call fills: its index, start and end.
    let mut filled: Option<(usize, usize, usize)> = None;

    pos += 1;
    let result: i32 = 'outer: loop {
        if !(pos < len && js[pos] != 0) {
            pos = start;
            break 'outer -3;
        }
        let c = js[pos];
        if c == b'"' {
            if no_tokens {
                break 'outer 0;
            }
            if toknext >= count {
                pos = start;
                break 'outer -1;
            }
            filled = Some((toknext, start + 1, pos));
            toknext += 1;
            break 'outer 0;
        }
        if c == b'\\' && pos + 1 < len {
            pos += 1;
            match js[pos] {
                b'"' | b'/' | b'\\' | b'b' | b'f' | b'r' | b'n' | b't' => {}
                b'u' => {
                    pos += 1;
                    let mut i = 0;
                    while i < 4 && pos < len && js[pos] != 0 {
                        let h = js[pos];
                        let hex = (h >= 48 && h <= 57) || (h >= 65 && h <= 70) || (h >= 97 && h <= 102);
                        if !hex {
                            pos = start;
                            break 'outer -2;
                        }
                        pos += 1;
                        i += 1;
                    }
                    pos -= 1;
                }
                _ => {
                    pos = start;
                    break 'outer -2;
                }
            }
        }
        pos += 1;
    };

    let mut at = 0;
    put(out, &mut at, result as u32)?;
    put(out, &mut at, pos as u32)?;
    put(out, &mut at, toknext as u32)?;
    put(out, &mut at, 0xFFFF_FFFF)?;
    if !no_tokens {
        let shown = if toknext < count { toknext } else { count };
        let mut k = 0;
        while k < shown {
            let (ty, s, e) = match filled {
                Some((idx, s, e)) if idx == k => (4u32, s as u32, e as u32),
                _ => (0, 0, 0),
            };
            put(out, &mut at, ty)?;
            put(out, &mut at, s)?;
            put(out, &mut at, e)?;
            put(out, &mut at, 0)?;
            k += 1;
        }
    }
    Ok(at)
}
