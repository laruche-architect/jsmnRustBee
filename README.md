# jsmnRustBee

A port of [jsmn](https://github.com/zserge/jsmn), a minimalistic JSON tokenizer written in C, to Rust, written leaf by
leaf by AI agents through the [hive](https://github.com/Bee-ruche/hive) (Bee / La Ruche): a test project of the hive's
controller. **Independent of the jsmn project and not affiliated with it.**

- `reference/`: jsmn's own files, unchanged (`reference/README.md` names the commit). jsmn is by Serge Zaitsev, under
  the MIT licence (`reference/LICENSE.txt`).
- `port/`: the Rust port. Each leaf (`port/src/<leaf>.rs`) is one function that must answer exactly as jsmn's own
  does; `port/LEAVES.md` says what each is given and answers. A leaf uses `core` only: no `std`, no allocation, no
  `unsafe`.
- `harness/`, `bee/`: how a leaf is compared with the original: a driver over each, a generator of cases, the build
  scripts, and the sandbox they run in (`bee/README.md`).
- `hive/`: the project's settings, tasks and charter for the hive.

The port covers jsmn's default build (no `JSMN_STRICT`, no `JSMN_PARENT_LINKS`).

The port is a derived work of jsmn, under the same MIT licence (`LICENSE`).
