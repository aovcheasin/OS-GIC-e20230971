# OS Lab 4 — Linux I/O Redirection and Pipelines

- **Student Name:** AOV CHEASIN
- **Student ID:** e20230971
- **Ubuntu username on the server:** gic-aov-cheasin
- **My values** (`oslab values lab4`): `status = paid`, `other = clear`

Input, `data/events.csv` (header plus six personal records):

```text
status,count
paid,7
clear,3
paid,3
paid-late,99
paid,7
clear,6
```

`data/expected.txt` holds `3`, the expected number of matching records.

---

## Core 1 — Select, extract and count

The three commands, saved in `evidence/commands.txt`:

```bash
cd "$OSLAB_WORKSPACE/lab4"
grep '^paid,' data/events.csv | tee evidence/selected.txt
grep '^paid,' data/events.csv | cut -d, -f2 | tee evidence/fields.txt
grep '^paid,' data/events.csv | wc -l > evidence/normal.txt
diff -u data/expected.txt evidence/normal.txt
```

| evidence file | content |
|---|---|
| `selected.txt` | `paid,7` · `paid,3` · `paid,7` |
| `fields.txt` | `7` · `3` · `7` |
| `normal.txt` | `3` |
| `diff -u` | no output — the count agrees with `expected.txt` |

The pattern `^paid,` is anchored at the start of the line and ends with the comma, so it matches the
first field exactly. `paid-late,99` is **not** selected: after `paid` comes `-`, not `,`.

**What changed between the stages.** The first stage is the unchanged `grep`: it prints the three
whole rows. In the second stage the rows become the **input** of `cut -d, -f2`, which keeps only
field 2 of each row, so three quantities appear instead of three records. In the third stage `grep`
is piped into `wc -l`, which never looks at the contents: it counts the lines it receives, so the
answer is 3 — the number of **matching records**.

The quantities are 7, 3, 7: their sum is 17, which is a different question. This task asks for a
record count, so `wc -l` is the right stage. `tee` was used on the first two commands so the output
stayed visible while being saved; `>` was enough for the third, since only the file matters.

## Core 2 — Changed inputs and missing files

```bash
printf 'status,count\nclear,2\n' > data/no-match.csv
cp -- data/events.csv data/changed.csv
printf 'paid,7\npaid-late,99\n' >> data/changed.csv
grep '^paid,' data/no-match.csv | wc -l > evidence/edge.txt
grep '^paid,' data/changed.csv | wc -l >> evidence/edge.txt
```

`evidence/edge.txt`:

```text
0
4
```

- `no-match.csv` holds only `clear`, so nothing matches: **0**.
- `changed.csv` is the original six records plus one `paid,7` and one `paid-late,99`. The extra
  `paid,7` adds **one row, not seven**, and `paid-late,99` must not add a row at all, so the count is
  **4**.

Which test catches which mistake:

| mistake | the test that catches it |
|---|---|
| **Prefix matching** — accepting `paid-late,99` as `paid` | the second count on `changed.csv`: with a sloppy pattern such as `^paid` the answer becomes 5, not 4. The comma in `^paid,` is what makes the field exact. |
| **Counting quantities instead of records** — summing field 2 | `normal.txt` (`3`) compared with `diff -u` against `expected.txt`. Summing would give 17 or 21, and the quantities in `fields.txt` (7, 3, 7) show why a sum is a different question. |
| **Discarding earlier results with `>`** | the second command into `edge.txt` uses `>>`. With `>` it would replace the file and the `0` from the first test would be lost, leaving a single line. |

### Missing input, streams and status

```bash
cat data/missing.csv > evidence/stdout.txt 2> evidence/stderr.txt
echo $? > evidence/status.txt
```

| file | content |
|---|---|
| `stdout.txt` | empty |
| `stderr.txt` | `cat: data/missing.csv: No such file or directory` |
| `status.txt` | `1` |

`>` and `2>` separate the two streams: the diagnostic is written to stream 2, so the normal output
file stays empty while the error file holds the message. `echo $?` had to run **immediately** after
`cat`, because any later command replaces the status. A non-zero status is the machine-readable proof
that `cat` failed; the diagnostic alone only shows text.

### Why a pipeline can succeed while its input failed

```bash
cat data/missing.csv | wc -l   # prints 0, and $? is 0
```

A pipeline reports the status of its **last** stage. `cat` failed, but `wc` received empty input,
counted 0 lines and succeeded, so the pipeline reports 0. A zero status here proves nothing about
whether the input was read.

## Plus — no-match status versus missing file

```bash
grep '^paid,' data/no-match.csv
echo $? > evidence/plus-status.txt
```

No line is printed and the status is **1** (`evidence/plus-status.txt`). This is not a missing-file
error: `grep` found the file and read it, but selected nothing. For `grep`, 1 means "no matching
line" and 2 means "an error". The missing-file case earlier gave a diagnostic on stderr and status 1
from `cat`; the diagnostic on stderr is what distinguishes "could not read" from "no match".

## Challenge — display and save both streams

```bash
cat data/events.csv data/missing.csv 2>&1 | tee evidence/challenge.txt
```

`evidence/challenge.txt` holds all six data rows followed by
`cat: data/missing.csv: No such file or directory`.

`2>&1` must come **before** the pipe: it points stream 2 at wherever stream 1 currently points, and
that has to happen while both still lead into the pipe. Written after the pipe it would redirect into
the pipe's own process, which does not exist at that point. Without `2>&1` the diagnostic goes
straight to the terminal, `tee` only ever sees stdout, and the saved file would hold the data rows
and no error — displayed, but not saved.

## Prediction and debrief

Prediction saved with `oslab predict lab4` before the experiment:

| question | prediction | after the lab |
|---|---|---|
| the first selected quantity | `7` | `7` — the first matching row is `paid,7` |
| the number of matching records | `3` | `3` — three `paid,` rows; `paid-late` is excluded |
| which stream carries the error | `2` | `2` — stderr, proved by `stdout.txt` being empty |

The first quantity (`7`) and the record count (`3`) are different numbers on purpose: it is easy to
answer one and report it as the other. The debrief (`oslab debrief lab4`) confirms the same answers.

## Live checkpoint

Run during the checkpoint window with `oslab checkpoint lab4`: read the records it shows and answer
first, then create the checkpoint CSV with the commands it prints, and stay in `lab4/`.

```bash
# save the full rows whose first field exactly matches my status
grep '^paid,' <checkpoint csv> > evidence/checkpoint-selected.txt
# save the record count, one line, beside evidence/
grep '^paid,' <checkpoint csv> | wc -l > checkpoint.txt
oslab check lab4
```

The fifth milestone then checks the new CSV, the matching rows and the count.

## Submission files

```text
lab4/
├── README.md
├── checkpoint.txt              # one line: the wc -l record count
└── evidence/
    ├── challenge.txt           # both streams displayed and saved
    ├── checkpoint-selected.txt # the matching rows from the checkpoint CSV
    ├── commands.txt            # the actual commands I ran
    ├── edge.txt                # 0 then 4, appended with >>
    ├── fields.txt              # quantities 7, 3, 7
    ├── normal.txt              # record count 3
    ├── plus-status.txt         # grep no-match status 1
    ├── selected.txt            # the three matching rows
    ├── status.txt              # cat status 1
    ├── stderr.txt              # the missing-file diagnostic
    └── stdout.txt              # empty
```
