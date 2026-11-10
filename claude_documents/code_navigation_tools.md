# Code navigation tools for AI assistants

## Graphify (looked at 2026-11-10, not adopted)

[Graphify](https://graphify.com/what-is-graphify) is an open-source (MIT) CLI
tool and Claude Code skill. It parses a codebase with tree-sitter, writes a
knowledge graph to local files (plus a `GRAPH_REPORT.md` architecture
summary), and lets the assistant query that instead of searching the files.

**Decision:** not worth it for geocal now (maintainer agreed, 2026-11-10).

Reasons:

* **There's a more accurate tool already.** `make lint` writes a real
  `compile_commands.json` (`script/make_compile_commands.py --clangd`),
  which clangd uses. That gives exact cross references and type
  hierarchies, including templates and macros (`GEOCAL_IMPLEMENT`, the
  serialization macros), which a tree-sitter parse only approximates. For
  most questions, plain text search has been enough.
* **SWIG isn't covered.** Much of the Python-facing structure is in the
  ~230 `.i` files, and tree-sitter has no standard grammar for SWIG
  interface files. The graph also wouldn't link Python callers through SWIG
  to the C++ classes, which is the connection that matters most here.
* **Noise.** The ~107 MB of committed generated wrappers
  (`bindings/python/swig`), `thirdparty/` and `unit_test_data/` would have to
  be excluded.
* **Freshness.** The graph has to be rebuilt as the code changes (the main
  weakness reviewers mention), and Phases 5–6 of
  `cpp_modernization_and_library_plan.md` (`std::shared_ptr`, nanobind)
  change nearly every header.
* **Unverified claims.** The token savings quoted for it range from 5x to
  70x.

Where it might help: geocal is large (about 400 C++ files plus the Python
package), with deep class hierarchies (`ImageGroundConnection`, `Orbit`,
`Camera`, `RasterImage`), so a prebuilt "who calls / derives from X" map
could save some searching on broad questions.

**When to revisit:** after Phase 6 (nanobind, no `.i` files, bindings are
plain C++ that tree-sitter can parse), or if sessions start spending a lot
of time on code searches. A cheap trial: run it on `lib/` and
`python/geocal` only, with the exclusions above, and compare its answers on
a few real questions (e.g. "what uses `SpiceHelper::parse_time`") against
clangd's.

Sources: [graphify.com](https://graphify.com/what-is-graphify),
[graphify.com: Claude Code guide](https://graphify.com/blog/how-to-give-claude-code-a-code-knowledge-graph),
[CodeConductor review](https://codeconductor.ai/blog/graphify-review/),
[Augment Code overview](https://www.augmentcode.com/learn/graphify-knowledge-graph-codebase-skill).
