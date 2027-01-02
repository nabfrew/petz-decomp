# Finding what keeps a file incomplete

Run these from the repository root with the same local inputs as progress.py.

    python tools/object_report.py --structural --details
    python tools/object_report.py 56 141 --json

The first command selects incomplete objects with zero outstanding recorded functions. The second gives all reasons and names for the selected files. Without either filter the text summary lists incomplete files and JSON includes all files.

* **left** counts unmatched recorded functions at their original owner.
* **order** uses the same minimum number out of place as progress.py. The pairs shown by --details witness reversals in the current sequence. Several pairs can involve one move.
* **data** counts findings from data_check, including uncertain owners. One symbol can appear at both candidate owners.
* **later** counts copies that progress.py warns about because an earlier copy matches. The final link can discard these. The object still has to match in isolation to count as complete.

# Testing a substitution

    python tools/link_trials.py 98 100 140 --each
    python tools/link_trials.py 141 --original-base --json
    python tools/link_trials.py 141 --original-base --check

By default the control substitutes every complete source object into the original link. Use --original-base to start with just the split original. The last trial adds all candidates together. With --each there is also a trial for each candidate alone. A candidate already in the control is an error.

The delta is the change in the number of differing section bytes relative to the original, compared with the control. Zero delta can hide differences at different addresses. Check the absolute counts, layout, imports, exports and relocations. link_compare excludes the usual time stamps and debug fields. --check requires all these comparisons to agree for every link and refuses any source object supplemented with pieces from the original. It still allows whole stand-ins outside the selection.

The tools leave src/, include/ and the progress rules alone. The linker uses a temporary folder in build/. These comparisons say nothing about gameplay.
