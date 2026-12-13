# jsmnRustBee: the architect's charter

## The goal

A Rust port of jsmn, the minimalistic JSON tokenizer in C, whose results match the C original exactly. The right to it:
jsmn is published under the MIT licence, which lets anyone study, change and publish it; the port is published under the
same licence. This project is a test of the hive's controller (the tick that keeps a project moving with no prompt from
its architect): small on purpose, four leaves, one account.

## What counts as progress

A leaf (`port/src/<leaf>.rs`) that answers, byte for byte, as jsmn's own function does on cases the judge draws when it
judges (`bee/reference/project.json`, `port/LEAVES.md`). Each task is one leaf, goal « correct ». Nothing else counts.

## Where the work is

Four leaves (`port/LEAVES.md`): `primitive` and `string`, the two small functions; `parse`, the tokenizer itself; `resume`,
the same parser called twice (`jsmn-0004`, in the backlog, which needs `jsmn-0003`: the cutter publishes it once `parse` is
done). The cases were drawn and checked on 2026-12-13 against solutions kept outside the repository. The plan is complete:
no more lines are to come (`cutter.plan_complete`).

## What is never a task

A change of `reference/`, `harness/`, `bee/` or of a leaf's given and answer; a way round a leaf's rules; speed.

## The maintainer's private check of accepted work

The judge of this project draws fresh cases at each judgement and keeps no file of private cases. The architect's check,
on each accepted commit before it is published, is therefore fresh draws of their own, in a container with no network:
the candidate's unit built as the judge builds it, against the original built from `reference/`, on **three draws of
twice the manifest's count of cases each, with a seed of the maintainer's own** (32 bytes from `/dev/urandom` for each draw,
never one the judge or a bee has seen), plus the fixed edge cases the generator always draws first. Any difference in any
draw fails the check. The diff of the commit is read whole as a stranger's, and the sources its candidate names (none are
expected) are read before anything is published.

## Opening

A trial: one account, the architect's own (`members.only`), which owns the repository and works from its branches
`hive-own/hive/...` (`docs/join.md`, "The project's owner, as its own bee"). The trial's settings hold it: no age floor, the
account trusted (`members.all_trusted`), no wait, 50 deals a day. Nobody else is invited, the project is opened to no one
else, it is not listed among the hive's projects and it is announced nowhere, until the architect says so; before another
account is named, the age floor goes back to 90 or more and `members.all_trusted` is set false.
