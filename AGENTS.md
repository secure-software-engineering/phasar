# PhASAR: Notes for Coding Agents

PhASAR is a C++20 static-analysis framework on LLVM IR (IFDS/IDE, monotone, WPDS solvers; call graphs; alias analyses).

## Repository layout

- `include/phasar/<Lib>/`: public headers. Add every new header to the aggregating header `include/phasar/<Lib>.h`.
- `lib/<Lib>/`: sources and private headers; mirrors `include/phasar/`.
- `include/phasar/PhasarLLVM/`, `lib/PhasarLLVM/`: everything depending on LLVMCore. Only `PhasarLLVM` libraries may link LLVMCore; others may use LLVMSupport.
- `unittests/`: gtest unit tests; mirrors `include/phasar/`.
- `test/llvm_test_code/<dir>/`: C/C++ sample programs compiled to `.ll` for tests.
- `tools/`: `phasar-cli`, `myphasartool` (example tool), others.
- `utils/`: helper scripts.

## Build

See `BUILD.md`. Key facts:

- CMake (>= 3.23) + Ninja; clang (>= 20) recommended. Ensure submodules are checked out first (`git submodule update --init`).
- LLVM must be built with RTTI (apt `llvm-dev` is). On Debian-based systems, `utils/InstallAptDependencies.sh` installs the dependencies.
- `PHASAR_LLVM_VERSION` selects LLVM (16 to 23.1, default 16).
- `CMAKE_BUILD_TYPE` defaults to Debug. Use Debug for unit tests and debugging, Release for timing and real-world inputs.
- Library sources are globbed (`file(GLOB_RECURSE ...)`): re-run CMake after adding a source file.
- The build dir contains `compile_commands.json` for clangd.

## Tests

- Register a new unit test in the directory's `CMakeLists.txt`, usually by adding it to the `*Sources` list that is passed to `add_phasar_unittest`.
- Build all: target `PhasarUnitTests`; run all: target `check-phasar-unittests` or `ctest`. Run one binary directly with `--gtest_filter=...`.
- Test inputs: write a C/C++ source under `test/llvm_test_code/<dir>/`, add it to that directory's file list, which calls `generate_ll_file(FILE ... DEBUG)` (optionally `MEM2REG`).
  `foo.c` yields `foo_c_dbg.ll` (or `foo_c_m2r_dbg.ll`) under `<build>/test/llvm_test_code/<dir>/`;
  use `psr::unittest::PathToLLTestFiles` from `unittests/TestUtils/TestConfig.h`.
- Never write LLVM IR as a string in a test (`parseAssemblyString`, IR literals). Write a C/C++ source instead.
- Resolve LLVM values by source location with `testingLocInIR(Loc, IRDB)` from `unittests/TestUtils/SrcCodeLocationEntry.h` (`LineColFunOp`, `LineColFun`, `ArgInFun`, `RetStmt`, `OperandOf`, `GlobalVar`, `FuncByName`, ...).
  Take line/col from the source and the instruction's `!DILocation` in the `_dbg.ll`; add the opcode to disambiguate.
  Do not look values up by IR name, PhASAR id, metadata id, or instruction index: these are not stable.
- Every bug fix gets a unit test or LIT test.

### LIT tests

End-to-end tests of `phasar-cli`, checked with `FileCheck`.

- Need `lit` and `FileCheck` (e.g. apt `llvm-<N>-tools`), and clang/clang++.
- Run: target `check-phasar-cli` (builds `phasar-cli` and the `.ll` files). CI runs `check-phasar-unittests` and `check-phasar-cli`.
- The suite currently covers only `test/llvm_test_code/taint_analysis/` and `test/llvm_test_code/xtaint/` (`add_lit_testsuite` in `test/llvm_test_code/CMakeLists.txt`).
  There, a `.c`/`.cpp` file is a LIT test iff it contains `RUN:`.
- Substitutions: `%phasar-cli`, `%llvm_test_code` (generated `.ll` files in the build dir), `%config` (`config/` in the source tree), `%clang`, `%clangpp`.
- Two forms:
  - Registered source (via `generate_ll_file`): `RUN:` on `%llvm_test_code/<dir>/<name>_c_dbg.ll`.
  - Standalone source, not in `CMakeLists.txt`: `// RUN: %clang %s -S -emit-llvm -g -w -o %t`, then run `%phasar-cli` on `%t`.
- One `RUN:` per analysis, piped to `FileCheck %s -check-prefix=<analysis>`; the check line matches the reported location `<dir>/<file>:<line>:<col>:`.
  Example: `test/llvm_test_code/taint_analysis/double_free/df_01.c`.

## Formatting and checks

- `.clang-format` (LLVM-based) is authoritative. CI checks it via pre-commit (`.pre-commit-config.yaml`, clang-format 19.1.7).
  Setup: `pip install pre-commit`, then `pre-commit install` in the repo root.
  Run `pre-commit run --files <files>` on touched files.
  Other clang-format versions may reformat untouched lines; do not commit such churn.
- `utils/run-phasar-checks.sh` runs clang-tidy with fixes over the code base (expensive).
- Code and comments are ASCII only. 80 columns.

## Coding conventions

PhASAR follows the LLVM Coding Standards
(https://llvm.org/docs/CodingStandards.html) plus the project conventions
(https://github.com/secure-software-engineering/phasar/wiki/Coding-Conventions).
Older code predates some rules (include guards, `IFDSTabulationProblem` inheritance, positional initializers); follow the rules below, not the surrounding legacy code.
Summary:

### Naming and style

- Types, variables, fields: `CamelCase`. Functions: `camelBack`.
- Type aliases for template parameters: `lower_case_t` (e.g. `d_t` for `D`).
- Loop bodies always in braces.
- No integer typedefs (`using Id = uint32_t`).
  For ids use `PHASAR_STRONG_TYPEDEF(namespace, uint32_t, Name)` from `phasar/Utils/StrongTypeDef.h`;
  it also provides `hash_value`, `llvm::DenseMapInfo` and `std::hash`.
  Index by id with `TypedVector`, `TypedArray`, `BitSet<IdT>`, `SparseBitSet<IdT>`, `ValueIdMap<IdT, ValueT>`;
  no casts from ids to integers in user code.
- No reference data members. Use pointer or `NonNullPtr` instead.
- Prefer `enum class`. Enums with more than two variants use the `.def`-macro pattern that also generates `to_string` (see `phasar/PhasarLLVM/Utils/DataFlowAnalysisType.h`).
  Bit flags use `phasar/Utils/EnumFlags.h`.
- Trailing return types only to avoid repeating a namespace/class qualifier.
- Order struct members by descending alignment.
  Construct structs with designated initializers and a trailing comma (one field per line).
- Callback parameters: `std::invocable<Args...> auto Cb` or `std::predicate<Args...> auto Pred`;
  avoid bare `auto` or unconstrained `typename FnT`.
  Use `llvm::function_ref` where type erasure is wanted.
- Prefer `llvm::SmallVector` over `std::vector`.
- Prefer `llvm::DenseMap`/`llvm::SmallDenseMap` over `std::unordered_map` and `llvm::DenseSet`/`llvm::SmallDenseSet` over `std::unordered_set` if reference-stability is not needed.

### Headers and files

- New headers: `#pragma once` only, no additional include guard.
- Every file starts with the copyright block (see existing files).
- Include order (clang-format enforces it): PhASAR, LLVM, other quoted includes, then `<STL/libc>`.
- Forward-declare PhASAR types where possible; `#include` non-PhASAR headers.
  Use `extern template` for heavy templates.
- Keep functions out of headers unless they are one or two lines without extra includes, or a benchmark shows a gain.

### Language rules

- C++20; modules strictly opt-in.
- No mutable globals. `constexpr` (rarely `constinit`) globals are fine;
  use a getter with a function-local `static` for mutable state.
  Exception: `static` `llvm::cl` options in tool sources.
- Avoid exceptions. Move constructors, move assignments and destructors are `noexcept`.
- Use `llvm::raw_ostream`, never `<iostream>`.
- Impossible cases: Prefer `llvm::report_fatal_error(...)`, not `llvm_unreachable` (the latter is UB in release builds).
- Debug output: `PHASAR_LOG_LEVEL(level, msg)` / `PHASAR_LOG_LEVEL_CAT(level, cat, msg)` from `phasar/Utils/Logger.h`, not ad-hoc prints.
- No new third-party dependencies; prefer LLVM/STL utilities.

### Comments

- Short and precise; one line is usually enough.
  Do not restate what names, types or the next line already say.
- API doc comments answer: is this the API I need, and how do I use it correctly. No implementation details.
- Implementation comments explain *why* an important decision was made.

## Writing analyses

- New IFDS/IDE problems satisfy the `IFDSProblem`/`IDEProblem` concepts (`phasar/DataFlow/IfdsIde/IFDSProblem.h`, `IDEProblem.h`), using `IfdsIdeProblemMixin`.
  Do not derive from `IFDSTabulationProblem`/`IDETabulationProblem` (legacy).
  Example: `IDEExtendedTaintAnalysis`.
- Solvers take the problem by pointer and do not own it.
- Exposing an analysis in `phasar-cli`: add it to `phasar/PhasarLLVM/Utils/DataFlowAnalysisType.def`, add `tools/phasar-cli/Controller/AnalysisControllerX<Name>.cpp`, and dispatch it in `AnalysisController.cpp`.

## Design conventions

- Public APIs favor usability and readability;
  internals may trade that for performance if documented, abstracted and benchmarked.
- Data-oriented design for graphs and solvers:
  rare features must not widen the storage of the common case.
  Keep them in side maps behind presence bits; keep hot keys as dense ids so `BitSet`s stay usable.
- Types stored in a `ValueCompressor`/`Compressor` (nodes, facts) should be as small as possible, ideally one word (`llvm::PointerIntPair`).
- Budgets/caps: only those needed for correctness or termination get a real default.
  All others default to unlimited (`SIZE_MAX`/`UINT32_MAX`) and are documented as optional precision/latency budgets.
- Alias-analysis neutrality: `LLVMAliasInfoRef` / `LLVMAliasIteratorRef` may be backed by unification-based or inclusion-based analyses.
  Do not assume alias sets form a partition or have a canonical representative.
- Reuse existing utilities before writing new ones, e.g. call-graph SCCs via `psr::computeCGSCCs` (`phasar/ControlFlow/CGSCCs.h`).
- `HelperAnalysisConfig{.PTATy = AliasAnalysisType::AndersenOTF}` ignores `CGTy`: the call graph comes from the on-the-fly Andersen analysis.
  For a CHA/OTF/VTA base call graph pick a different `PTATy` (default `CFLAnders`).

## Git

- `development` receives changes only via reviewed pull requests (squash merge). `master` holds releases.
- Feature branches: `f-CamelCaseName`, branched from `development`.
- No force-pushes.
- Record breaking public-API changes under `## development HEAD` in `BreakingChanges.md`.
