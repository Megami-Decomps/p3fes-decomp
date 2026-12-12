# Documentation

See the [project README](../README.md) for the supported version and the quickstart.

## Code reconstruction

- [Contributing](CONTRIBUTING.md): setup, matching rules, the plausibility gate, the merge
  gates and the recovery workflow.
- [Reading progress](progress.md): what the matching and linked badges count and how to
  regenerate them.
- [Byte-match CI](ci-byte-match.md): the workflow that rebuilds the image with the real
  compiler and checks the published progress figures against the build, its pinned toolchain and
  what to set up before enabling it.
- [Glossary](glossary.md): the shorthand used by the tools and the rest of `docs/`.
- [Matching heuristics](matching.md): compiler and ABI background, and the source shapes that
  reproduce retail code.
- [Matching levers](matching-levers.md): the "Before you demote" checklist and every documented
  lever, indexed by residual.
- [Recovering a near-miss](recovery_playbook.md): the loop, symptom by symptom, with worked
  examples.
- [Recovery notes](notes/README.md): measurements, residuals and levers recorded while functions were recovered.
- [Name provenance](naming.md): where every first-party function and global name came from.
- [Prefixes](prefixes.md): the developer prefixes in the game's credits and the files they own.
- [Vendor code](vendor-code.md): what third-party code is excluded and why, and what the audit before publication changed.
- [Linking](linking.md): when a unit links as a real C object, what blocks it, and what a
  demoted function keeps.
- [SDK symbol tools](sdk-symbols.md): optional matching against a user-supplied SDK archive
  corpus, and promotion of unambiguous names.
- [MWCCPS2 debugger](mwccps2-debugger.md): the optional compiler-stage debugger in its sibling
  repository.

### Translation units

- [Finding and proving translation units](tu_split.md): the evidence rules, the `h_camp.c`
  result, and the checklist for the next unit.
- [Translation-unit census](tu_census.md): the whole-image census, the corrections landed so
  far, and the appendix evidence for per-range call prototypes.
- [mdlEffect call prototypes](mdlEffect_tu_boundary_evidence.md): the call sites that cannot
  share one prototype, and why two functions stay `NONMATCHING`.
- [y_misc call prototypes](y_misc_tu_boundary_evidence.md): per-callee prototype and return
  width evidence for the merged Yajima unit.

## Builds

- [Building](building.md): requirements, build targets, generated files and checksum
  troubleshooting.
- [Toolchain](toolchain.md): the original compiler and assembler, the per-unit exceptions and
  the evidence for them.

## Retail data notes

- [Engine guide for modders](engine-for-modders.md): trace field actors, skill effects, scripts, sound and the pharmacy UI.
- [Script command index](data/script-commands.md): look up COMM handlers, pop counts and field examples.
- [BGM track listing](bgm-tracks.md): the tracks in `BGM.CVM` identified so far.

## Scope notes

- [Roadmap](roadmap.md): the remaining work, as a guide to useful contributions.
- [PC port feasibility](pc-port-scope.md): which code a reimplementation would need and what
  it could replace. This is a scope analysis, not a project goal; the project does not build a
  port.
