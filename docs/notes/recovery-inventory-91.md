# Recovery inventory 91: A6: function contracts

a work branch · a6comments · 2026-12-11, 21:51–23:32 EST. Started from (`00bb3aec7f`). Merged green (`a24935d3aa`) before final gates. The only conflict was the line between the marker and `btlCameraInitStateAttackSlip`: kept the new `BtlCamera* camera` signature with no blank line.

Applied all **194** approved blocks in `a6rev-comments.tsv` (102 ACCEPT, 92 EDIT). The text of each contract matches `final_comment` after undoing C comment line wrapping. The one REJECT, `psStatusSpriteInit`, got no new text: the existing five-file mapping in `src/Event/Fcl/fclMisc.c` is more specific. Per the review, closed the two blank lines below its marker. That makes **195** existing definitions visible as documented to the census.

## Scope

Directory | Files | ACCEPT | EDIT | Source commit
:--- | ---: | ---: | ---: | :---
`src` | 7 | 4 | 14 | `c8afebbf4e`
`src/Battle` | 12 | 43 | 23 | `5abea91b4c`
`src/Camp` | 2 | 6 | 0 | `e87df1bcf3`
`src/Event` | 6 | 5 | 6 | `9c4f1a9414`
`src/Event/Fcl` | 4 | 7 | 6 | `fac62794a5`
`src/Graphics` | 1 | 1 | 0 | `c3d7d0d42b`
`src/Graphics/Effect` | 2 | 3 | 0 | `4eed34005d`
`src/Graphics/Model` | 3 | 7 | 5 | `f95135cbf2`
`src/Kernel` | 1 | 0 | 4 | `32336ad760`
`src/Kernel/Kwln` | 2 | 4 | 7 | `cdc9fb13c2`
`src/Kosaka` | 5 | 6 | 2 | `9326ed118f`
`src/Kosaka/Field` | 1 | 0 | 1 | `3ee366b0c6`
`src/Main` | 1 | 0 | 4 | `353748f7c6`
`src/Main/Battle/Cmd` | 7 | 4 | 6 | `4a95de0949`
`src/Main/Battle/Panel` | 1 | 0 | 1 | `2ea59078d4`
`src/Main/Battle/Result` | 2 | 1 | 2 | `a8c2a2aa00`
`src/Main/OpEd` | 1 | 2 | 0 | `fa266ef213`
`src/Main/Social` | 4 | 4 | 3 | `e457d8fd0a`
`src/Scene` | 2 | 4 | 3 | `e432f8bb17`
`src/Script` | 2 | 0 | 2 | `f9e4467381`
`src/Yajima` | 2 | 1 | 3 | `705a8de46d`
**Total** | **68** | **102** | **92** | **21 groups**

## Placement and review differences

- Applied the definition rule in `docs/CONTRIBUTING.md` and the tag rule in `docs/naming.md`: contract, optional provisional tag, retail marker, signature, with no intervening space. Of the 191 markers, 99 had intervening blank lines and 19 had intervening pragmas. Kept the pragma sequences and measured notes above the contract. Replaced 16 marker suffixes with reviewed headers. In particular, `effMiscRand` returns a 32-bit word; only the float wrapper masks to 24 bits. Marker addresses, case and status and all 20 provisional tags are unchanged.
- The four unmarked definitions were matched by file and name, not by address: `btlBoss.c:btlBossEc1a4HasPartnerUnit`, `btlPacket.c:btlPacketTeardown`, `kwln.c:kwlnCreateDirectionalLight` and `scrTraceCode.c:PopFloat`. Their blocks directly precede `static inline`.
- Replaced stale summaries rather than leaving two contracts. Retained useful context such as the editor controls, facility mapping, formation offsets, command and selector numbers, and run observations. No new HP threshold is claimed for `pbTryAutoHeal`. Its two inputs remain unresolved.
- Separate name-review follow-up: the reviewer identified `fclShopScriptClose` as zero-argument COMM 44 (`gScrCmdTable` at `0x007b92b0`, slot `0x007b9410` → `0x0040d540`); its provisional tag still says the command is not isolated. `brDataFindLearnRange` also has a historical interval caveat in its tag. Neither tag nor any registry was edited.

## Gates

Final source `8b65b757fe`, private epyc checkout against the baseline report. Checked all 68 files against `a24935d3aa` after the merge: same non-comment source lines, directives, marker keys/status and tags; 50 CRLF, 18 LF. `git diff --check` with `cr-at-eol` and `eol_check.py` passed (0 wrong endings).

| Check | Result |
| :--- | :--- |
| Full verify | 14,049 rows, **0 status changes**, **0 normalized_diff changes**, 0 compile errors. 10,247 MATCH, 3,800 NONMATCHING, 2 STUB; first-party 8,238 MATCH / 8,245. |
| `decomp_lint.py --severity error` | 580 files, **0 findings**. Also compared all severities without line numbers: 0 new, one fewer warning (4,057 → 4,056); 17 info unchanged. Kept the existing `FlashBoxEmitQuads` measurement within the six-line marker window by wrapping the contract in two lines. |
| `configure.py --force-split`, `ninja -j4` | Both SHA-1 checks OK: image `9203646d9aa48ff24eb4ba4b328b02df468a9483`, executable `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`. |
| `link_report.py`, `progress.py --check-dir` | Same complete link report as (9,396 functions, 258 objects, 206 units linked); progress and README agree. |
| `ninja protos lint literals data protonames`, relocation | Passed, 0 new parameter disagreements and 0 wrong call targets. |
| Plausibility and other audits | All plausibility flags including `--argcast`, name audit/truth and duplicates, provisional, returns and defuse passed. P4 body checks skipped (checkout not mounted). No new return findings, no defuse conflicts. |
| `ninja readability` | Passed: `fn_nocomment` **195 → 0**. No area or total above baseline. Unit-level warnings are advisory. |

Per the train notes, stopped the batch runner after the passing readability gate, before the baseline refresh completed. Baseline lowering and the dashboard refresh belong to the combined train, not to this branch. The preliminary run included the full test suite (1,617 passed, 4 skipped, 12 subtests passed). The train runs the final integrated tests; the 593 test count is not a claim about 594.

## Orpheus references

No names, interfaces, data or code changed. As a cross-check, `git grep -I -F -w` for all 194 function names in Orpheus `origin/main` (`79c3f3b9ee`), excluding `parked/p4`, matched 78 names on 224 lines across 41 files. Source/header/override hits: `effMiscRand` (`src/platform/kernel_init.c`, `src/platform/pad/input_script.c`), `kwlnTaskPrintTrees` (`src/platform/kernel_thread.c`), `MT_Scene_WrapAngles` (`include/p4pc/libc_rename.h`), `tmxCopyViaScratchpad` and `frFontRasterUploadGlyph` (`overrides/0010e630.c` and `overrides/003b3f90.c`). Other hits are in config, documentation and tools. No port-side edits required.
