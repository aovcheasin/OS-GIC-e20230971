# OS Lab 3 — Wildcards, Hard Links and Symbolic Links

- **Student Name:** AOV CHEASIN
- **Student ID:** e20230971
- **Ubuntu username on the server:** gic-aov-cheasin
- **My values** (`oslab values lab3`): `name = market`, `tag = backup`, `v1 = 568`, `v2 = 585`

---

## Core 1 — Wildcards on my own files

`notes/` holds five names (`ls -a notes`):

```text
.market.txt   market.log   market1.txt   market2.txt   market12.txt
```

The three expansions, saved in `evidence/wildcards.txt`:

```bash
cd "$OSLAB_WORKSPACE/lab3"
{
  printf '<%s>\n' notes/*.txt
  printf '<%s>\n' notes/"$name"?".txt"
  printf '<%s>\n' 'notes/*.txt'
} | tee evidence/wildcards.txt
```

Output:

```text
<notes/market12.txt>
<notes/market1.txt>
<notes/market2.txt>
<notes/market1.txt>
<notes/market2.txt>
<notes/*.txt>
```

- **`*` is any number of characters, including none**, so the first list holds all three `.txt` names, `market12.txt` too.
- **`?` is exactly one character.** In `notes/"$name"?".txt"` the quoted `$name` gives `market`, then exactly one character, then `.txt` — so only `market1.txt` and `market2.txt`. `market12.txt` has two characters before `.txt`, so it is left out.
- **Quotes switch expansion off.** In the third line the pattern is quoted, so `printf` receives the literal text `notes/*.txt` instead of file names.
- `.market.txt` is **hidden**: a wildcard never matches a name that starts with `.`. `market.log` ends in `.log`, not `.txt`, so no `.txt` pattern selects it.

## Core 2 — Rename, break, and reuse the old name

All of this ran in `links/`:

```bash
cd "$OSLAB_WORKSPACE/lab3/links"
cat "$name.txt"                            # version 568
ln "$name.txt" "$name-hard.txt"            # hard link: second name for the same inode
ln -s "$name.txt" "$name-soft.txt"         # symbolic link: stores the text market.txt
mv -- "$name.txt" "$name-$tag.txt"         # rename the original report
printf 'version %s\n' "$v2" > "$name.txt"  # somebody creates a new file with the old name
```

The four names afterwards (`ls -li`):

| name | inode | link count | `cat` reads |
|---|---:|---:|---|
| `market-backup.txt` — the original, renamed | 18752155 | 2 | `version 568` |
| `market-hard.txt` | 18752155 | 2 | `version 568` |
| `market-soft.txt` → `market.txt` | 18743358 | 1 | dangling, then `version 585` |
| `market.txt` — the new file | 18743360 | 1 | `version 585` |

- **Hard link.** `market-hard.txt` and `market-backup.txt` show the **same inode number, 18752155**, and a link count of 2. They are one file with two names, so renaming one name changed nothing: the hard link still printed `version 568`.
- **Symbolic link.** `market-soft.txt` has **its own inode, 18743358**, and its content is only the path `market.txt`. After the rename no file had that name any more, so reading it failed even though the link itself existed:

  ```text
  cat: market-soft.txt: No such file or directory
  ```

  That is a **dangling** link. The error and the `readlink` output are in `evidence/links.txt`.
- **New file, old name.** Once `printf … > market.txt` created a new file, the symbolic link worked again — but it printed `version 585`, the **new** file, because it only repeats a name. The hard link kept printing `version 568`, because it points at the inode, not at a name. See `evidence/replacement.txt`.

What surprised me was the symbolic link: it is not attached to any file, only to a *name*, so it silently rebinds to whatever takes that name next.

## Core 3 — Repair and prove it

From `links/`, I deleted the broken link and made it again with a **relative** target that leads to the renamed report:

```bash
cd "$OSLAB_WORKSPACE/lab3/links"
rm -- "$name-soft.txt"
ln -s "$name-$tag.txt" "$name-soft.txt"
cat "$name-soft.txt"        # version 568
readlink "$name-soft.txt"   # market-backup.txt
```

A relative target is read **from the folder that holds the link**, so `market-backup.txt` means `links/market-backup.txt`. The hard link was not touched and the report was not renamed back.

**Decision:** The relative target is resolved from the link directory and still works when the whole folder moves together; an absolute target would point to the old location and could break.

## Milestones

```text
PASS: wildcards: evidence/wildcards.txt holds your three expansions
PASS: hard link: market-hard.txt and market-backup.txt are the same file (version 568)
PASS: symbolic link: market-soft.txt stores a relative target that reaches market-backup.txt
PASS: new file: market.txt holds version 585 and is separate from the version 568 file
PASS: evidence/links.txt records the failure after the rename and the repaired link
milestones: 5/5
```

## Prediction and debrief

Prediction saved on 2026-11-06 (`oslab predict lab3`), before the experiment — all three marked answers were right:

| question | my prediction | after the lab |
|---|---|---|
| Can `cat market-soft.txt` read a file after `mv market.txt market-backup.txt`? | `no` | `no` — it dangles |
| `cat market-hard.txt` after a new `market.txt` holds `version 585` | `568` | `568` |
| `cat market-soft.txt` at the same moment | `585` | `585` |

Why they differ: a hard link points at the original file's inode, while a symbolic link stores a name, so a new file with the old name is followed by the symbolic link but not by the hard link. The debrief (`oslab debrief lab3`) confirms the same three answers.

## Plus — one more pattern

Saved in `evidence/plus.txt`:

```bash
printf '<%s>\n' notes/"$name"[12].txt
printf '<%s>\n' notes/"$name"[!1]*
```

`[12]` selects one character that is `1` or `2` → `market1.txt`, `market2.txt`.
`[!1]*` selects one character that is **not** `1`, then anything → `market2.txt` and `market.log`.

My guess differed on the second pattern: I expected only `market2.txt` and overlooked `market.log`, because the character after `market` is a dot, a dot is not `1`, and `*` covers the rest.

## Challenge — three names, one inode

Saved in `evidence/challenge.txt`. In `extra/`, `one.txt` was given two more hard links:

| state | link count | `cat two.txt` |
|---|---:|---|
| `one.txt`, `two.txt`, `three.txt` (inode 19529766) | 3 | `keep me` |
| after `rm -- one.txt` | 2 | `keep me` |
| after `rm -- two.txt` | 1 | `keep me` |

The data is **not** gone after deleting `one.txt`, and not after `two.txt` either: the inode is freed only when the **last name** is removed, that is when the link count reaches zero. The storage is then released when it is also no longer open by any running process.

## Live checkpoint

Run with `oslab checkpoint lab3` during the checkpoint window: five questions about a new case with its own names and a chain of two symbolic links, then the chain is built and repaired by hand, and the output is saved in `evidence/checkpoint.txt`. `oslab check lab3` then shows a sixth milestone, `checkpoint`.

## Submission files

```text
lab3/
├── README.md
└── evidence/
    ├── challenge.txt     # link counts while three names come and go
    ├── checkpoint.txt    # output saved during the live checkpoint
    ├── links.txt         # before the rename, after it, after the repair, Decision:
    ├── plus.txt          # how [12] and [!1]* differ from my guess
    ├── replacement.txt   # the new file that took the old name
    └── wildcards.txt     # the three expansions
```
