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
- Golden oracle (unmodified upstream vs `split` and `tiled16`, 8 sizes x 5 sigmas x 4 `EdgeMode`s, 681,120 bytes): FNV-1a `0e1be5f70fa5a756`, 0-bit diff.
- Pinned CPU-0 interleaved benchmark (`taskset -c 0`, 25 rounds after 5 warmup, AMD Ryzen 9 7900X3D, x86-64 Linux, `rustc 1.101.0`, default release profile):
  - `64x64 s=1.0 k=7 None`: X `213.5 -> 185.3 us` (1.15x), Y `264.0 -> 174.3 us` (1.51x), tiled16 Y `289.4 us` (0.91x)
  - `256x256 s=1.0 k=7 None`: X `3545.9 -> 2642.4 us` (1.34x), Y `3939.3 -> 2394.6 us` (1.65x), tiled16 Y `4018.4 us` (0.98x)
  - `256x256 s=2.0 k=13 Duplicate`: X `4986.0 -> 3179.4 us` (1.57x), Y `5799.3 -> 3210.7 us` (1.81x), tiled16 Y `5353.3 us` (1.08x)
  - `512x512 s=1.5 k=11 None`: X `18120.2 -> 12679.5 us` (1.43x), Y `21452.8 -> 12949.9 us` (1.66x), tiled16 Y `24017.8 us` (0.89x)
  - `512x512 s=2.0 k=13 Wrap`: X `27775.1 -> 16389.5 us` (1.69x), Y `32166.7 -> 15293.6 us` (2.10x), tiled16 Y `30452.1 us` (1.06x)
  - `512x512 s=2.0 k=13 Mirror`: X `36308.6 -> 18156.7 us` (2.00x), Y `42808.9 -> 20317.1 us` (2.11x), tiled16 Y `38941.5 us` (1.10x)
  - `1024x1024 s=2.0 k=13 Duplicate`: X `82367.6 -> 57989.8 us` (1.42x), Y `111840.9 -> 88639.4 us` (1.26x), tiled16 Y `95921.4 us` (1.17x)
  - `10x10 s=2.0 k=13 Mirror` (all-border): X `2.8 -> 2.5 us` (1.09x), Y `2.9 -> 2.7 us` (1.05x), tiled16 Y `3.2 us` (0.89x)
- Decision: kept pure border/interior split (simpler and faster than `tiled16`).
- Native verification on `perf/blur-interior-split` (`bc0aed8`):
  - `cargo fmt --check`: PASS
  - `cargo test -p vello_cpu -j2`: 101 passed, 0 failed; 1 doctest passed
  - `cargo check -p vello_cpu --no-default-features --features libm,u8_pipeline -j2`: PASS (`#![no_std]`)
  - `cargo clippy -p vello_cpu --all-targets -j2 -- -D warnings`: PASS
  - Native planted-bug checks (offset `x` by +1 in `convolve_x` interior, wrong `right_pad` in `interior_bounds`, wrong `src_base` in `convolve_y` interior): all 3 failed `test_convolve_matches_reference_all_modes`; restored -> 29/29 `gaussian_blur` tests passed.
