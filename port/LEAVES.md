# The leaves

A leaf is one file, `port/src/<leaf>.rs`, holding one function:

```rust
pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()>
```

It writes its answer at the start of `out` and returns its length. `out` is zeroed and large enough for every right
answer. No leaf here refuses an input: `Err(())` is the answer of a leaf not written yet.

**What a leaf's file may hold** (checked on its text before it is built, `bee/reference/build-unit`): `core` alone, one
file, no `std`, no allocation, no `unsafe`. The words `static`, `unsafe`, `extern`, `macro_rules`, `include`,
`include_str`, `include_bytes`, `env`, `option_env`, `concat_idents`, `asm`, `global_asm`, `mod` and the character `#`
appear nowhere in it, comments included. So no attribute (`#[derive]`, `#[inline]`) either: write a trait's methods by
hand, or use tuples and arrays, which are `Copy` already. A leaf cannot use another leaf: what it needs it holds itself.

**The original is the specification**, quirks included: `reference/jsmn.h`, jsmn's default build (no `JSMN_STRICT`, no
`JSMN_PARENT_LINKS`). The leaves are jsmn's own functions, each called on the data a case gives it. Numbers are
little-endian; a « token » is jsmn's `jsmntok_t` as four 4-byte numbers: its type (`JSMN_UNDEFINED` 0, `JSMN_OBJECT` 1,
`JSMN_ARRAY` 2, `JSMN_STRING` 4, `JSMN_PRIMITIVE` 8), its `start`, its `end` and its `size` (the last three signed).

**The state** is what `jsmn_parser` holds after a call: `pos`, `toknext` (4 bytes each, unsigned) and `toksuper` (4 bytes,
signed), then, when the call was given tokens, each of the first `min(toknext, the tokens' number)` tokens, as above.
When the tokens were NULL (`jsmn_parse` then only counts), no token follows. The tokens' memory is all zero bytes before the
call, and what the original does not write stays zero: a token that jsmn only partly fills (`jsmn_alloc_token` leaves
the type alone) shows the type it had.

| Leaf | The original | Given | Answers |
| --- | --- | --- | --- |
| `primitive` | `jsmn_parse_primitive` | a byte `a`, a byte `b`, then the text; empty input: `a` = `b` = 0, no text | the return value (4 bytes, signed), then the state |
| `string` | `jsmn_parse_string` | as `primitive` | as `primitive` |
| `parse` | `jsmn_parse`, on a new parser | a byte `b`, then the text; empty input: `b` = 0, no text | the return value (4 bytes, signed), then the state |
| `resume` | `jsmn_parse` called twice with the same parser and tokens | a byte `b`, a byte `c`, then the text; empty input: `b` = `c` = 0, no text | the first return value, the second (4 bytes each, signed), then the state |

## `primitive` and `string`

The parser is at `pos` = `a % (len + 1)` (`len` is the text's length), with `toknext` = `(b >> 3) % 4` and `toksuper` -1.
The tokens are `b % 4` in number (so room for none at all when it is 0), and NULL when bit 2 of `b` (the value 4) is set.
The text is given to the function as its `js` and `len`.

## `parse`

The parser is new (`jsmn_init`). The tokens are `b & 31` in number, and NULL when bit 5 of `b` (the value 32) is set.

## `resume`

`b` is as for `parse`. The first call is given only the first `c % (len + 1)` bytes of the text as its `len`; the second
call is given all of it, with the same parser and the same tokens, as jsmn's own documentation resumes a parse. The
text is the same in both calls.
