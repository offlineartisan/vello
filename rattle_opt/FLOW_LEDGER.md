# Flow Ledger: `linebender/vello`

## Phase 1: Scout & Policy
- Base commit: `upstream/main` (`b14c41d`).
- License: `Apache-2.0 OR MIT` (permissive). `vello_cpu/src/filter/gaussian_blur.rs` header verified.
- AI policy: Linebender LLM policy (`AGENTS.md#contribution-policy`, `.github/pull_request_template.md`) — welcome with explicit LLM disclosure, clean minimal diff, human ownership.
- Constraints: `#![forbid(unsafe_code)]`, `#![no_std]`, workspace clippy lints.
- Open PRs checked: #2185, #2184, #2181, #2180, #2189, #2190, #2177, #2175 (no overlap with `convolve_x`/`convolve_y` border/interior split).

## Phase 2: Rattle Proofs & Bridge (`rattle_opt/`)
- Crates: `//base:vello_base`, `//opt:vello_opt`, `//:vello_bridge`, `//:libvello_rattle.so`.
- All crates: `#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, 0 axioms, 0 `unsafe`.
- Reuse: `@rattle_dsp_proofs//dsp_core` (`fir_mac32`, `fir_mac_f32x8`, `load_f32x8`, `store_f32x8`, `Canon`, `GridIndex`, `SimdLanes`, `Lanes`, `Dot`).
- `dup_scan.py --min 2 --extra rattle_opt`: **0** duplicates of `dsp_core`.
- `bazel test --jobs=2 --nocache_test_results //base/... //opt/...`:
  - `//base:vello_base_test`: **PASSED** (0.0s)
  - `//opt:vello_opt_test`: **PASSED** (0.0s)
- `bazel build --jobs=2 //:vello_bridge //:libvello_rattle.so`: **PASSED** (2.1s, 136,288 bytes).
- Codegen (`objdump -d bazel-bin/libvello_rattle.so`): 0 `ud2` traps; 20 `%ymm` instructions in `vello_opt::convolve_rgba2_f32x8`.
- Planted-bug check (Rattle): corrupted `let base = row_off + (xi - radius);` to `let base = row_off + xi;` in `opt/src/lib.rt` -> `bazel build //opt:vello_opt` **FAILED** with counterexample `base=1, xi=1, radius=1`; restored -> clean rebuild **PASSED**.
- C FFI parity (`harness/verify_ffi.c` compiled with `-O2 -ffp-contract=off -Wall -Wextra -Werror`): **163/163** checks passed (0-bit diff across 8 sizes, 5 radii, 4 `EdgeMode`s, 2 non-standard `(radius, klen)` pairs, and 8-lane SIMD `convolve_rgba2_f32x8`).

## Phase 3: Native Backport, Oracle & Benchmarks
(Updated on `perf/blur-interior-split` verification run.)
