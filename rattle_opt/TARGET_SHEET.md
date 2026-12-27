# Target Sheet: `linebender/vello`

- **Repository:** `https://github.com/linebender/vello` (base branch: `main`)
- **Effective license:** `Apache-2.0 OR MIT` (permissive; verified `vello_cpu/src/filter/gaussian_blur.rs:2` SPDX header `Apache-2.0 OR MIT`)
- **AI / contribution policy:** Linebender LLM policy (`AGENTS.md#contribution-policy`, `.github/pull_request_template.md`): LLM-generated code is welcome with clear human review and explicit LLM disclosure in the PR description.
- **CLA / DCO:** No DCO `Signed-off-by` requirement stated in `CONTRIBUTING.md`.
- **Lint & safety constraints:** `vello_cpu/src/lib.rs` sets `#![forbid(unsafe_code)]`, `#![no_std]`, and workspace Linebender lint set in `Cargo.toml`.
- **Target file:** `vello_cpu/src/filter/gaussian_blur.rs:202-293`
- **Target symbols:** `convolve_x` (lines 202-244) and `convolve_y` (lines 251-293)
- **Shipped callers:**
  - `GaussianBlur::execute_lowp()` -> `apply_blur()` -> `convolve()` -> `convolve_x()` / `convolve_y()`
  - `DropShadow::execute_lowp()` -> `apply_blur()` -> `convolve()` -> `convolve_x()` / `convolve_y()`
  - Public entry point: `RenderContext::push_layer(Layer { filter: Some(Filter::from_primitive(FilterPrimitive::GaussianBlur { .. })), .. }, ..)`
- **Contract regime:** Regime B (exact IEEE-754 binary32 left-to-right per-tap accumulation order, 0 ULP on x86-64 Linux)
- **Planned optimization:**
  1. Split `convolve_x` into left border `[0..x_start)`, branchless contiguous interior `[x_start..x_end)`, and right border `[x_end..width)` eliminating per-tap `EdgeMode` dispatch, bounds checks, and `Pixmap::sample` / `set_pixel` row arithmetic inside the inner loop.
  2. Split `convolve_y` into top border `[0..y_start)`, branchless interior `[y_start..y_end)`, and bottom border `[y_end..height)` with row-level `EdgeMode` hoisting and cache-friendly strip accumulation (keeping exact `j = 0..kernel.len()` tap order, 0 ULP, 100% safe `#![no_std]` Rust).
- **Open PRs to avoid:** #2185 (lowp 8-bit products), #2184 (SIMDify highp pack), #2181 (Bgra8), #2180 (gradient LUT clamp), #2189 (wide scene panic), #2190/#2177/#2175 (glifo).
- **Test commands:**
  - `cargo test -p vello_cpu`
  - `cargo clippy -p vello_cpu --all-targets`
  - `cargo fmt --check`
  - Golden oracle dump across 8 sizes (including `width < 2 * radius`), 6 sigma pairs, and all 4 `EdgeMode`s (`TOTAL_BYTES=1626624 TOTAL_FNV=eb3bb2892143bad5`).
