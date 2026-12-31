//! The leaf `resume` (port/LEAVES.md): jsmn's `jsmn_parse`, default build, called twice with the same
//! parser and tokens, first on a prefix of the text, then on all of it.

const OBJECT: i32 = 1;
const ARRAY: i32 = 2;
const STRING: i32 = 4;
const PRIMITIVE: i32 = 8;

const NOMEM: i32 = -1;
const INVAL: i32 = -2;
const PART: i32 = -3;

/// The most tokens a case gives (`b & 31`).
const MOST: usize = 31;

struct Token {
    kind: i32,
    start: i32,
    end: i32,
    size: i32,
}

impl Token {
    fn open(&self) -> bool {
        self.start != -1 && self.end == -1
    }
}

struct Parser {
    pos: usize,
    toknext: usize,
    toksuper: i32,
    tokens: [Token; MOST],
    /// How many tokens the caller gave, or `None` when they were NULL.
    room: Option<usize>,
}

impl Parser {
    fn alloc(&mut self, room: usize) -> Option<usize> {
        if self.toknext >= room {
            return None;
        }
        let at = self.toknext;
        self.toknext += 1;
        let token = &mut self.tokens[at];
        token.start = -1;
        token.end = -1;
        token.size = 0;
        Some(at)
    }

    fn fill(&mut self, at: usize, kind: i32, start: usize, end: usize) {
        let token = &mut self.tokens[at];
        token.kind = kind;
        token.start = start as i32;
        token.end = end as i32;
        token.size = 0;
    }

    /// The last token still open among the first `below`, if any.
    fn last_open(&self, below: usize) -> Option<usize> {
        self.tokens[..below].iter().rposition(Token::open)
    }

    fn grow_super(&mut self) {
        if self.toksuper != -1 && self.room.is_some() {
            self.tokens[self.toksuper as usize].size += 1;
        }
    }

    fn primitive(&mut self, js: &[u8]) -> Result<(), i32> {
        let start = self.pos;
        while self.pos < js.len() && js[self.pos] != 0 {
            match js[self.pos] {
                b':' | b'\t' | b'\r' | b'\n' | b' ' | b',' | b']' | b'}' => break,
                32..=126 => self.pos += 1,
                _ => {
                    self.pos = start;
                    return Err(INVAL);
                }
            }
        }
        if let Some(room) = self.room {
            match self.alloc(room) {
                Some(at) => self.fill(at, PRIMITIVE, start, self.pos),
                None => {
                    self.pos = start;
                    return Err(NOMEM);
                }
            }
        }
        self.pos -= 1;
        Ok(())
    }

    fn string(&mut self, js: &[u8]) -> Result<(), i32> {
        let start = self.pos;
        self.pos += 1;
        while self.pos < js.len() && js[self.pos] != 0 {
            let c = js[self.pos];
            if c == b'"' {
                if let Some(room) = self.room {
                    match self.alloc(room) {
                        Some(at) => self.fill(at, STRING, start + 1, self.pos),
                        None => {
                            self.pos = start;
                            return Err(NOMEM);
                        }
                    }
                }
                return Ok(());
            }
            if c == b'\\' && self.pos + 1 < js.len() {
                self.pos += 1;
                match js[self.pos] {
                    b'"' | b'/' | b'\\' | b'b' | b'f' | b'r' | b'n' | b't' => {}
                    b'u' => {
                        self.pos += 1;
                        let mut i = 0;
                        while i < 4 && self.pos < js.len() && js[self.pos] != 0 {
                            if !js[self.pos].is_ascii_hexdigit() {
                                self.pos = start;
                                return Err(INVAL);
                            }
                            self.pos += 1;
                            i += 1;
                        }
                        self.pos -= 1;
                    }
                    _ => {
                        self.pos = start;
                        return Err(INVAL);
                    }
                }
            }
            self.pos += 1;
        }
        self.pos = start;
        Err(PART)
    }

    /// One call of `jsmn_parse`: the parser goes on from where it was left.
    fn parse(&mut self, js: &[u8]) -> Result<i32, i32> {
        let mut count = self.toknext as i32;
        while self.pos < js.len() && js[self.pos] != 0 {
            let c = js[self.pos];
            match c {
                b'{' | b'[' => {
                    count += 1;
                    if let Some(room) = self.room {
                        let at = self.alloc(room).ok_or(NOMEM)?;
                        self.grow_super();
                        let token = &mut self.tokens[at];
                        token.kind = if c == b'{' { OBJECT } else { ARRAY };
                        token.start = self.pos as i32;
                        self.toksuper = at as i32;
                    }
                }
                b'}' | b']' => {
                    if self.room.is_some() {
                        let kind = if c == b'}' { OBJECT } else { ARRAY };
                        let at = self.last_open(self.toknext).ok_or(INVAL)?;
                        if self.tokens[at].kind != kind {
                            return Err(INVAL);
                        }
                        self.tokens[at].end = self.pos as i32 + 1;
                        self.toksuper = match self.last_open(at) {
                            Some(outer) => outer as i32,
                            None => -1,
                        };
                    }
                }
                b'"' => {
                    self.string(js)?;
                    count += 1;
                    self.grow_super();
                }
                b'\t' | b'\r' | b'\n' | b' ' => {}
                b':' => self.toksuper = self.toknext as i32 - 1,
                b',' => {
                    if self.room.is_some() && self.toksuper != -1 {
                        let kind = self.tokens[self.toksuper as usize].kind;
                        if kind != ARRAY && kind != OBJECT {
                            let found = self.tokens[..self.toknext]
                                .iter()
                                .rposition(|t| (t.kind == ARRAY || t.kind == OBJECT) && t.open());
                            if let Some(at) = found {
                                self.toksuper = at as i32;
                            }
                        }
                    }
                }
                _ => {
                    self.primitive(js)?;
                    count += 1;
                    self.grow_super();
                }
            }
            self.pos += 1;
        }
        if self.room.is_some() && self.last_open(self.toknext).is_some() {
            return Err(PART);
        }
        Ok(count)
    }

    /// What `jsmn_parse` returns: the count or the error.
    fn call(&mut self, js: &[u8]) -> i32 {
        match self.parse(js) {
            Ok(count) => count,
            Err(error) => error,
        }
    }
}

fn put(out: &mut [u8], at: &mut usize, word: [u8; 4]) {
    out[*at..*at + 4].copy_from_slice(&word);
    *at += 4;
}

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    let (b, rest) = match input.split_first() {
        Some((&b, rest)) => (b, rest),
        None => (0, input),
    };
    let (c, js) = match rest.split_first() {
        Some((&c, js)) => (c, js),
        None => (0, rest),
    };
    let cut = usize::from(c) % (js.len() + 1);
    let mut parser = Parser {
        pos: 0,
        toknext: 0,
        toksuper: -1,
        tokens: core::array::from_fn(|_| Token { kind: 0, start: 0, end: 0, size: 0 }),
        room: if b & 32 != 0 { None } else { Some(usize::from(b & 31)) },
    };
    let first = parser.call(&js[..cut]);
    let second = parser.call(js);

    let mut at = 0;
    put(out, &mut at, first.to_le_bytes());
    put(out, &mut at, second.to_le_bytes());
    put(out, &mut at, (parser.pos as u32).to_le_bytes());
    put(out, &mut at, (parser.toknext as u32).to_le_bytes());
    put(out, &mut at, parser.toksuper.to_le_bytes());
    // With NULL tokens nothing was allocated, so `toknext` is 0 and no token follows.
    for token in &parser.tokens[..parser.toknext] {
        put(out, &mut at, token.kind.to_le_bytes());
        put(out, &mut at, token.start.to_le_bytes());
        put(out, &mut at, token.end.to_le_bytes());
        put(out, &mut at, token.size.to_le_bytes());
    }
    Ok(at)
}
