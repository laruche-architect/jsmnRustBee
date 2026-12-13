//! A wrong `primitive`, which the project's judge check expects the judge to refuse: it answers nothing at all.
//! No part of the port.

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    let _ = (input, out);
    Ok(0)
}
