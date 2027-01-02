# Testing class layout and header order

All commands run from the repository root. These searches compile temporary copies with the project flags. They never write source files or add matches to progress. Use the original compiler and game as for check.py. For an experimental Wibo run add `--wibo PATH`.

## Layout explorer

    python tools/layout_explorer.py VeterinaryHistory src/Petz/VeterinaryInfo.cpp --field m_infos --field m_biorhythms
    python tools/layout_explorer.py Stack src/Engine/XStack.cpp --target RestoreState --paired --with build/stack.txt

The first command measures the class and the offset and width of each public field. The second tests whether the first field of Stack could belong to its base. Save the following as build/stack.txt, preserving tabs.

```
@@ include/Stack.h
class DebugStackInfo : public DebugInfo {
};
====
class DebugStackInfo : public DebugInfo {
protected:
	int m_saved;
};
@@ include/Stack.h
	int m_saved;			// 0x04  number of saved states
====
	// m_saved inherited
```

Each @@ section names a file and a unique piece of its current text, followed by alternatives. With --paired the first alternatives go together, then the second and so on. The usual mode tries the Cartesian product. Use paired edits for a field moved into a base or a constructor moved outside its class. Use independent edits to vary a field type alongside alternative callers. A replacement can be empty.

The first source must see the class. A second compilation appends a size and field probe only to that file. Its code never enters the comparison. Use simple class names and public addressable fields. A size agreement alone cannot distinguish composition from inheritance. Inspect matching callers and RTTI before adopting a change.

## Header optimizer

    python tools/header_optimizer.py src/Behavior/Baskets.cpp --swap
    python tools/header_optimizer.py src/Engine/XSkeleton.cpp src/Engine/XSprite.cpp --in include/PetzCommon.h
    python tools/header_optimizer.py src/Engine/XStack.cpp --with build/inline.txt

The first two search uninterrupted runs of literal includes. Each pair of one-based line numbers moves the first line to the second position, or exchanges them with --swap. A blank, comment-only line or directive ends a run. The last command takes explicit edits in the same format as the explorer, for instance to relocate an inline definition. Include sets must stay unchanged.

## Reading results

The first row is the control. The ten best alternatives are ordered by broken complete objects, lost matches, target distance, complete objects, new matches, function order, problem count and RTTI. Order counts displaced functions. RTTI estimates misplaced or missing class descriptors with known owners and unique addresses. It can detect differences even in an otherwise complete object. Confirm by linking. Distance ignores branch destinations and only a verified match scores zero.

Use --json for every row in trial order, including compiler errors and lists of gains and losses. For text edits the choice is a list of zero-based indices, one per section. --limit counts the control and defaults to 100. --jobs defaults to three. Only the selected source files are scored. Recompile candidates with check.py --fresh, compare the whole tree with progress.py --against and check the link before submitting.
