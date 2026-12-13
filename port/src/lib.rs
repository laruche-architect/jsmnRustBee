//! The port: jsmn's leaves, one module each, rewritten in Rust.
//!
//! This file is the project's own (a candidate cannot change it). A leaf is one file, `src/<leaf>.rs`, and one
//! function, `answer`: the bytes it is given in, the bytes it answers written at the start of `out` (which is
//! zeroed and large enough for every right answer), and their count; or `Err(())`, a refusal. What each leaf
//! answers is said in `port/LEAVES.md`. A leaf uses `core` and nothing else: no `std`, no allocation, no `unsafe`.
//!
//! One leaf is built at a time (`--cfg unit="<leaf>"`, bee/reference/build-unit): a leaf's binary holds that leaf
//! and nothing of the others.
#![no_std]
#![forbid(unsafe_code)]

/// What every leaf is: bytes in, bytes out at the start of `out` and their count, or a refusal.
pub type Leaf = fn(&[u8], &mut [u8]) -> Result<usize, ()>;

#[cfg(unit = "primitive")]
pub mod primitive;
#[cfg(unit = "primitive")]
pub const ANSWER: Leaf = primitive::answer;

#[cfg(unit = "string")]
pub mod string;
#[cfg(unit = "string")]
pub const ANSWER: Leaf = string::answer;

#[cfg(unit = "parse")]
pub mod parse;
#[cfg(unit = "parse")]
pub const ANSWER: Leaf = parse::answer;

#[cfg(unit = "resume")]
pub mod resume;
#[cfg(unit = "resume")]
pub const ANSWER: Leaf = resume::answer;

