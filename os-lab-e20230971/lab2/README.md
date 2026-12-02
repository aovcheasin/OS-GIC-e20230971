# OS Lab 2 — Linux Navigation & File Management

- **Student Name:** AOV CHEASIN
- **Student ID:** e20230971
- **Ubuntu username on the server:** gic-aov-cheasin
- **My values** (`oslab values lab2`): file1 = tax summary.txt, file2 = vendor list.txt, owner = Audit, reader = Marketing, third = Support, amount1 = 412, amount2 = 450

---

## Core 1 — Build the Company Folders

From the lab folder `~/oslab-work/lab2`:

```bash
export OSLAB_WORKSPACE="${OSLAB_WORKSPACE:-$HOME/oslab-work}"
cd "$OSLAB_WORKSPACE/lab2"
mkdir -p "TechCorp/Audit/archive" "TechCorp/Marketing" "TechCorp/Support"
find TechCorp -type d
cat "incoming/tax summary.txt" "incoming/vendor list.txt"   # both files were still in incoming/ at this point
```

This created the three departments with `archive/` inside the owner department (Audit). The two incoming reports contain `amount,412` and `amount,450`.

## Core 2 — Move and Copy With Your Own Paths

Variables used (with double quotes so names with spaces stay one word):

```bash
file1='tax summary.txt'
file2='vendor list.txt'
owner=Audit
reader=Marketing
third=Support
```

Commands that worked (saved in `evidence/paths.txt`):

```bash
# Step 1 — from incoming/, relative destination
cd incoming
mv -- 'tax summary.txt' ../reports/

# Step 2 — from lab folder, absolute source and destination
cd "$OSLAB_WORKSPACE/lab2"
mv -- '/home/gic-aov-cheasin/oslab-work/lab2/incoming/vendor list.txt' '/home/gic-aov-cheasin/oslab-work/lab2/reports/'

# Step 3 — copy both reports from reports/ into owner department (originals stay)
cp -n -- 'reports/tax summary.txt' 'reports/vendor list.txt' 'TechCorp/Audit/'

# Step 4 — copy first report into archive with new name
cp -n -- 'reports/tax summary.txt' 'TechCorp/Audit/archive/first-original.txt'

# Step 5 — from reader department, read first report in owner department
cd "TechCorp/Marketing"
cat '../Audit/tax summary.txt'   # relative
cat '/home/gic-aov-cheasin/oslab-work/lab2/TechCorp/Audit/tax summary.txt'  # absolute
```

**Decision:** for step 2 I used **absolute** paths, because the source and the destination sit in different branches of the tree and an absolute path means the same place from any folder. A **relative** path (step 1: from `incoming/`, `../reports/`) is shorter and better when I am already in the right place, but it changes meaning as soon as `pwd` changes — which is exactly why step 5 needs both versions.

## Core 3 — Prove It

```bash
cd "$OSLAB_WORKSPACE/lab2"
cmp -- "reports/tax summary.txt" "TechCorp/Audit/tax summary.txt"
cmp -- "reports/vendor list.txt" "TechCorp/Audit/vendor list.txt"
# (no output = identical)
```

Path error test from the reader department:

```bash
cd "TechCorp/Marketing"
pwd
cat "reports/tax summary.txt"
# cat: 'reports/tax summary.txt': No such file or directory
cat "../../reports/tax summary.txt"  # works
```

Recorded in `evidence/paths.txt`:

```
Error: cat: 'reports/tax summary.txt': No such file or directory
Fix: ../../reports/tax summary.txt
```

Explanation: a relative path starts from the folder you are in. From `TechCorp/Marketing` there is no `reports/` folder, so `reports/...` fails even though the file exists. From there you must go up two levels (`../../`) to reach the lab folder, then down into `reports/`.

Final file list:

```bash
find incoming reports TechCorp -type f | sort | tee evidence/tree.txt
oslab check lab2
```

Result:

```
PASS: both files were moved into reports/ with their contents
PASS: TechCorp/Audit/ holds identical copies
PASS: archive/first-original.txt is a copy of your first file
PASS: evidence/paths.txt records a relative and an absolute path
PASS: evidence/paths.txt has your Error: line and a Fix: path that works from your reader department
PASS: checkpoint: evidence/checkpoint.txt holds the content of the target file
milestones: 6/6
```

## Prediction and Debrief

Prediction (`oslab predict lab2`, saved before the experiment):

- `relative`: `cd ~/oslab-work/lab2/report` (wrong — absolute and wrong folder name)
- `same`: `n` (correct)
- `after_mv`: `1` (correct)
- `after_cp`: `2` (correct)

Debrief (`oslab debrief lab2`, after the lab):

- `relative`: `../reports` (corrected — from `incoming/`, one `..` reaches the lab folder, then `reports/`)
- `same`: `n` (confirmed — from the lab folder, `../reports` would point to `oslab-work/reports`, not `lab2/reports`)
- `after_mv`: `1` (confirmed — `mv` moves the one file, it does not copy)
- `after_cp`: `2` (confirmed — `cp` keeps the original in `reports/` and adds one in `TechCorp/Audit/`)

Why a correct file name can still give "No such file or directory": the shell resolves a relative path from the current directory (`pwd`), not from the lab folder. If you are in the wrong folder, the path does not lead to the file even though the name is right.

## Live Checkpoint

Checkpoint case for this account (from `TechCorp/Marketing/drafts` to `TechCorp/Audit/vendor list.txt`):

- Relative path: `../../Audit/vendor list.txt`
- Number of `..`: `2`
- Arguments in `cat reports/vendor list.txt` (no quotes): `2` (split at the space)
- Parent folder (`..` from `TechCorp/Marketing/drafts`): `TechCorp/Marketing`

Saved output (`evidence/checkpoint.txt`):

```
amount,450
```

Command used:

```bash
mkdir -p "TechCorp/Marketing/drafts"
cd "TechCorp/Marketing/drafts"
cat '../../Audit/vendor list.txt' | tee "$OSLAB_WORKSPACE/lab2/evidence/checkpoint.txt"
```

## Plus — Find the Lost File

Saved in `evidence/plus.txt`:

```
From mess/c: mv -- '../a/b/lost file.txt' found.txt
From mess/a/b: cp -n -- '../../c/found.txt' '../../../TechCorp/Support/'
```

From `mess/a/b`, the source needs two `..` (`../../c/found.txt`) and the destination needs three (`../../../TechCorp/Support/`).

## Challenge — Wildcards

Saved in `evidence/challenge.txt`:

```
From lab2: cp -n -- reports/*.txt TechCorp/Support/
```

Quoting `*.txt` prevents shell expansion, so `cp` looks for a literal file named `*.txt`. The command does not copy `reports/.hidden.txt` because shell glob patterns do not match leading dots by default.

## Submission Files

```
lab2/
├── README.md
└── evidence/
    ├── checkpoint.txt
    ├── paths.txt
    ├── tree.txt
    ├── plus.txt
    └── challenge.txt
```

