# Building and checking a leaf

Everything of this project runs inside a sandbox: no network, nothing of your machine.

- With Docker: `docker build -t bee-jsmn bee/sandbox` (with network; before any project code has run since the clone),
  then `bee/sandbox/docker.sh sh bee/check.sh <leaf>`. (A worker through the hive's local launcher runs none of these
  by hand: `local.sh sandbox` builds the image itself, from the project's commit.)
- On a disposable Linux machine without Docker, with `gcc`, `libc6-dev`, `rustc` and `lld` installed:
  `bee/sandbox/sans-docker.sh sh bee/check.sh <leaf>`.

`<leaf>` is one of `primitive`, `string`, `parse`, `resume`: see [`port/LEAVES.md`](../port/LEAVES.md).

`bee/judge/known-failure/` is a wrong `primitive` that the project's judge check expects the judge to refuse. It is no
part of the port.

The files adapted from [cjsonRustBee](https://github.com/Bee-ruche/cjsonRustBee) say so at their top; their licence
is `bee/LICENSE-cjsonRustBee` (MIT).
