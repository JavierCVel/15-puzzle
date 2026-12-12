# 3D 15 Puzzle

A mobile-first, zero-dependency Progressive Web App (PWA) for speedsolving **2D (`3×3`–`8×8`)** and **3D (`2×2×2`–`4×4×4`)** sliding puzzles, built with a minimalist Swiss hardware aesthetic, WCA-style statistics, blindfolded (BLD) modes, and opt-in timestamped solve replays.

---

## Features

### Puzzle Dimensions & Modes
- **2D Sliding Puzzles:** `3×3`, `4×4` (15-puzzle), `5×5`, `6×6`, `7×7`, `8×8`
- **3D Sliding Cubes:** `2×2×2`, `3×3×3`, `4×4×4` (tile `1` defaults to the **Top-Left-Back** corner)
- **Game Modes:**
  - **Standard (`STD`)** — timer starts on first move, stops automatically when solved.
  - **BLD · Auto-Finish (`BLD AUTO`)** — tap to reveal and start memo clock; tiles mask on first move (or manual exec start) and auto-finish when solved.
  - **BLD · Submit (`BLD SUB`)** — manual submission with misplaced-tile highlighting on DNF and optional **Hide Empty Slot in BLD**.
- **Multi-Tile Sliding & Touch Glide:** Tap/click or glide continuously across aligned rows, columns, and 3D depth lines.

### 3D Visualization & Controls
- **3 Interactive 3D Views:**
  - **3D Cube** — custom software-projected interactive canvas with orbit drag and smooth slide animations.
  - **Plane** — slice-by-slice view along `X`, `Y`, or `Z`, with perpendicular movable tile peek and empty-slot auto-follow.
  - **N Layers** — side-by-side or stacked 2D layer grids (`2×2` grid on mobile `4×4×4`) with cross-layer Z-link highlights.
- **Hold-to-Peek `SOLVED` Reference:** Hold the `SOLVED` button (or `V` on desktop) to preview the solved cube layout without losing your current solve; release to resume immediately.
- **X-Ray & Focus Mode:**
  - **X-Ray** dims non-movable cubes so you can see and tap directly through to movable pieces.
  - **Focus** isolates tiles by **color group** or **face** (with 1-tap interactive legend chips), prioritizing movable tiles during hit-testing.
  - Configurable **Hidden / X-Ray Opacity** (`0%–45%`).
- **Optical Perspective & Spacing Sliders:** Live `GAP` (cube spacing) and `PERSP` (`0%` true Orthographic → `100%` wide perspective) sliders, each individually toggleable on/off from the solve stage.
- **Camera Rotation Lock:** Locks 3D cube orbiting so touch dragging glides tiles directly instead of rotating the camera.

### Customization (csTimer-Style 4-Tab Config)
- **Themes:** `Graphite` (dark) and `Paper` (light)
- **2D Pigment Schemes:** `Fringe Split`, `Fringe Rings`, `Rows`, `Columns`, `Matte Mono`
- **3D Pigment Schemes (order-aware):** `Order Layers`, `3D Fringe`, `3D Prism`, `3D Octants`, `Z Layers`, `Y Rows`, `3D Parity`, `Matte Mono`
- **3D Tile Numbering:** `1..N³` (Sequential), `1..N² / L` (Per Layer), `A1..D15` (Layer+Idx), `XYZ` (`111..444`), `A..Z` (BLD Letters), `BLANK` (Color Only)
- **3D Numbering Order Presets:** `Z → Y → X` (Back → Front), `Y → Z → X` (Top Floors), `X → Y → Z` (Left → Right), `Z → X → Y`, `Y → X → Z`, `X → Z → Y` — automatically updates `Order Layers`, `3D Fringe`, and `3D Octants` coloring.
- **Input & Feedback:** `0ms` / `50ms` slide motion, `Tile` / `Blank` keyboard axis, Touch Glide, Solved Dots, and synthesized Web Audio mechanical clicks.

### Timing, Statistics & Opt-In Replays
- **Session Telemetry:** Per-puzzle/per-mode sessions with `PB`, `Ao5`, `Ao12`, `Best Ao5`, `Best Ao12`, `Mean`, `STM`, `TPS`, and `MEMO`/`EXEC` splits.
- **Compact Text Backup:** Export and import all 2D & 3D sessions (`SP2_BACKUP_V1`).
- **Opt-In Timestamped Solve Replays:**
  - Records `[timestamp, cellIndex]` in memory during every solve and **only persists to `localStorage` if you tap `SAVE REC`** at the end of a solve.
  - Compact delta-encoded Base36 format (`sp2_replays_v1`).
  - Integrated into the fixed-height top stopwatch panel (`SAVE REC` + `REC` pill) with **0px** extra vertical space taken from the board.
  - Built-in playback engine with **Restart (`⏮`)**, **Pause/Play**, **Speed (`0.5×` / `1×` / `2×`)**, and **Exit** (restoring your active session without modifying saved settings).

### Keyboard Shortcuts
| Key | Action |
| --- | --- |
| `Arrows` / `WASD` | Slide tile (or blank, configurable) |
| `Q` / `E` | Slide along 3D depth (`-Z` / `+Z`) |
| `V` (hold) | Peek solved 3D reference |
| `1`–`4` | Select active slice in 3D Plane mode |
| `X` / `Y` / `Z` | Switch slice axis in 3D Plane / Layers mode |
| `Space` | Scramble / Reveal BLD / Submit BLD / Pause-Resume Replay |
| `R` | New Scramble / Restart Replay |
| `Esc` | Close sheet / Exit Replay |

### Running & Offline PWA Usage
Serve the repository over any static HTTP server (or GitHub Pages):

```bash
python3 -m http.server 8000
```

- Open in Safari / Chrome and use **Add to Home Screen** for fullscreen offline play via `sw.js`.
- All solve history, settings, and saved replays are stored locally in `localStorage`.

---

## Current Architecture Note: Single-File HTML vs. C++ / WebAssembly

Right now, the entire app lives in [`index.html`](index.html) + [`sw.js`](sw.js).

- **Is single-file HTML slower for gameplay?**
  **No.** For UI, 2D DOM transforms, 3D canvas projection (≤ 64 cubes), timer updates, and replay playback, modern JS engines run effortlessly at 60–120 FPS, and a single HTML file actually *improves* startup time and offline caching (1 request, zero framework/bundler overhead).
- **When does pure main-thread JS become a bottleneck?**
  1. **Heavy search algorithms (Solvers):** Optimal `4×4` (15-puzzle) IDA* search or multi-step `3×3×3` / `N×N` search evaluates millions of nodes per second. Running that on the main thread freezes touch/rendering, and JS incurs GC/boxing overhead compared to tight C++ bit-packed loops.
  2. **Code organization:** Once solver engines and workers are introduced, keeping heavy compute in separate modules (or a compiled `.wasm` binary) keeps the app clean and maintainable.
- **Recommended Hybrid Architecture:**
  Keep the fast, lightweight UI in HTML/JS, and run compute-heavy solvers inside a **Web Worker (`solver.worker.js`)** backed by **C++ compiled to WebAssembly (`solver.wasm`)** via Emscripten. Static hosting (GitHub Pages) and the PWA Service Worker (`sw.js`) serve and cache `.wasm` files seamlessly for 100% offline execution.

---

## Pending Features & Solver Roadmap

### 1. Puzzle Solver Suite (C++ → WebAssembly + Web Worker)

#### Phase 1 — Infrastructure & `3×3` (8-Puzzle) Optimal Solver
- **Goal:** Establish the clean C++ → WASM + Web Worker pipeline and prove end-to-end UI integration on `3×3` first.
- **Algorithm (`3×3`):**
  - State space is only `9! / 2 = 181,440` reachable states (diameter: `31` STM / `24` MTM).
  - **Bidirectional BFS** (or **IDA\* + Manhattan Distance + Linear Conflict**) finds guaranteed optimal solutions in **< 1–2 ms** with near-zero memory.
  - Support both move metrics cleanly:
    - **STM (Single-Tile Moves):** adjacent 1-tile moves (matches WCA/standard 8-puzzle metrics).
    - **MTM (Multi-Tile / Row-Col Slides):** sliding 1 or 2 tiles in a single tap (matches how players solve in this app).
- **App Integration:**
  - Add a **Solve / Hint / Inspect Optimal** trigger (non-intrusive, e.g., inside the post-solve flow or a practice-only tool so official timed solves stay fair!).
  - Feed the returned move sequence directly into the **existing Replay Playback Engine** so users can watch the solver execute step-by-step on the live board, or compare their solve's `STM` against optimal `STM`!

#### Phase 2 — `2×2×2` (3D 7-Puzzle) Optimal Solver
- **State space:** Only `8! / 2 = 20,160` reachable states.
- **Algorithm:** Exact **BFS / Bidirectional BFS** in C++ WASM solves any `2×2×2` scramble optimally in **< 1 ms** (3D axes `X`, `Y`, `Z`).
- Reuses the exact same 3D replay animation pipeline.

#### Phase 3 — `4×4` (15-Puzzle) Optimal Solver (Where C++ WASM Shines)
- **State space:** `16! / 2 ≈ 1.046 × 10¹³` states (diameter: `80` STM / `43` MTM).
- **Algorithm (Mobile-Friendly Low-Memory Optimal):**
  - **IDA\* with Walking Distance (WD) + Inversion Distance / Linear Conflict** in C++ WASM:
    - Walking Distance table is tiny (**~25 KB**, 24,964 states) and can be generated at WASM init in milliseconds — zero huge downloads for mobile PWA users!
    - Combined with fast 64-bit packed board representation (`uint64_t`, 4 bits per tile) and incremental Manhattan/WD updates in C++, optimal `4×4` solves typically complete in **10–150 ms** on modern phones/desktops.
  - *Optional desktop/high-speed upgrade:* Compact **5-5-5 Additive Pattern Database (PDB)** (~1.5 MB compressed, cached lazily by `sw.js`) for sub-10 ms worst-case 80-move instances.
- **Cancellation & Safety:** Worker supports instant abort/timeout via `worker.terminate()` or a shared cancellation flag if the user starts a new scramble mid-search.

#### Phase 4 — Larger 2D (`5×5`–`8×8`) & 3D (`3×3×3`, `4×4×4`) Solvers
- Optimal solving is computationally infeasible in real time (`27!/2 ≈ 5.4 × 10²⁷` for `3×3×3`; `25!/2` for `5×5`).
- **Algorithm (Human-Style Reduction + Optimal Endgame):**
  - **2D `5×5`–`8×8`:** Iterative **Fringe Reduction** (solve top row + left column with A* piece/pair placement, including corner-pair macros) until reduced to a `4×4` or `3×3` sub-board → hand off to Phase 1/3 optimal IDA* solver!
  - **3D `3×3×3` & `4×4×4`:** **3D Shell / Layer Reduction** (respecting the active 3D numbering order, e.g. Back → Front or Top Floors) using beam/A* macro placement down to a `2×2×2` (or `2×2×3`) core → finish optimally via Phase 2 BFS/IDA*!

#### Planned Repository Layout for the Solver Module
```text
/
├── index.html          # Main UI, renderer, timer, stats, replay engine
├── sw.js               # PWA cache (caches index.html + solver worker/wasm)
├── README.md
└── solver/             # (Planned)
    ├── cpp/
    │   ├── common.hpp      # Packed board states, move metrics (STM/MTM), coordinates
    │   ├── solver_2d.cpp   # 3×3 BFS/IDA*, 4×4 WD+IDA*, 5×5–8×8 Fringe Reduction
    │   ├── solver_3d.cpp   # 2×2×2 BFS, 3×3×3 & 4×4×4 Shell Reduction
    │   └── bindings.cpp    # Minimal C ABI exports for Emscripten WASM
    ├── build.sh            # emcc -O3 -msimd128 ... -> solver.wasm + solver.js
    ├── solver.worker.js    # Web Worker wrapper (non-blocking async solve API)
    └── solver.wasm         # Compiled WebAssembly binary (cached offline by sw.js)
```

### 2. Other Pending Enhancements
- [ ] **Replay Scrubber / Step-by-Step Controls:** Allow stepping forward/backward one move at a time (`◀` / `▶`) and scrubbing along a replay timeline.
- [ ] **Include Saved Replays in Backup Export/Import:** Optional toggle in `SP2_BACKUP` to back up and restore saved replays across devices.
- [ ] **Post-Solve Efficiency Stats:** Show user moves vs. solver optimal moves (move efficiency %) on completed `3×3`, `2×2×2`, and `4×4` solves (computed asynchronously after finish so it never interferes with live timing).
- [ ] **Optional Code Split:** Extract CSS/JS sections out of `index.html` into clean static ES modules if the codebase grows substantially alongside the solver UI.
