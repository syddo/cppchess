# Chess Game: Master Plan (C++ first, Rust port later)

Prepared for Syd, December 2026, v0.1. Intended as the spec an agentic coding loop (Muse Glimmer 1.5 via Ollama) works from.

## 1. Goal

A cross-platform desktop chess game where a human plays against a built-in AI engine, shipped with real installers for macOS, Windows and Linux. The C++ build is the **reference implementation**. A later Rust port reuses the same specs and test vectors, so correctness can be verified by number, not by feel.

## 2. Locked decisions

| Area | Decision |
| --- | --- |
| Language / standard | C++20 |
| Build | CMake (3.24+) with Ninja, dependencies via FetchContent |
| GUI | raylib 5.x (single dependency, statically linked, same code on all three OSes) |
| Tests | Google Test, plus perft as the engine oracle |
| Platforms | macOS, Windows, Linux |
| v1 features | Play vs built-in AI engine |
| Installers | CPack: .dmg (macOS), NSIS .exe (Windows), AppImage and .tar.gz (Linux) |
| CI | GitHub Actions matrix build (one runner per OS) |

Why raylib over SFML: one small dependency, trivial FetchContent integration, stable API (good for a local model that may hallucinate APIs), and enough for a board, sprites, text and drag-and-drop.

## 3. Non-goals for v1

- Online play, accounts, matchmaking
- UCI support and analysis mode (planned as v1.1)
- Opening book and endgame tablebases (v1.1+)
- Mobile and web builds
- Code signing and notarization (v1 ships unsigned; see section 9)

## 4. Architecture

Three layers with strict one-way dependencies, so the engine can be tested headlessly and later ported on its own.

1. **core**: board representation, move generation, rules (legality, check, mate, draws), FEN and PGN. No I/O, no threads, no GUI.
2. **engine**: evaluation and search, built on core. Runs on a worker thread, controlled through a small interface (`go(limits)`, `stop()`, `bestMove()`).
3. **app**: raylib GUI, game controller, settings persistence. The only layer that knows about windows, input and files.

The GUI never touches bitboards. It talks to a `Game` class (current position, legal moves for a square, `play(move)`, `undo()`, game result) and to the engine interface.

## 5. Engine spec

### 5.1 Core

- **Board**: bitboards (12 piece sets plus occupancy), with a mailbox array for fast piece lookup.
- **Move**: packed into 16 or 32 bits (from, to, flags: capture, promotion piece, en passant, castle, double push).
- **Move generation**: pseudo-legal generation, then legality check via make and test king safety. Sliding attacks: start with classical ray or loop-based attacks, upgrade to magic bitboards once perft passes.
- **State**: make and unmake with an undo stack storing captured piece, castling rights, en-passant square, halfmove clock and Zobrist hash.
- **Zobrist hashing** maintained incrementally.
- **Rules**: checkmate, stalemate, fifty-move rule, threefold repetition, insufficient material.
- **Notation**: FEN parse and write, SAN output for the move list, PGN export.

### 5.2 Search and evaluation (built in stages)

1. Material-only evaluation plus negamax with alpha-beta (depth-limited).
2. Iterative deepening, time management, stop flag.
3. Quiescence search.
4. Move ordering: transposition-table move, MVV-LVA captures, killer moves, history heuristic.
5. Transposition table (Zobrist key, depth, score, bound, best move).
6. Evaluation: piece-square tables (tapered middlegame and endgame, PeSTO-style), then optional pawn structure, mobility and king safety.
7. Later options: null-move pruning, late-move reductions, aspiration windows, check extensions.

### 5.3 Difficulty levels

Implemented as limits, not as hand-tuned tricks:

- Beginner: depth 1-2 with a small random choice among near-best moves
- Intermediate: depth 4 or 100 ms
- Advanced: depth 6 or 1 s
- Max: time-based (for example 5 s per move)

### 5.4 Threading

Search runs on `std::jthread`. The GUI thread polls an atomic result and never blocks. `stop()` sets an atomic flag checked every few thousand nodes.

## 6. GUI spec (raylib)

**Must have**

- 8x8 board, coordinates, flip board
- Click-to-move and drag-and-drop
- Legal-move dots, selected-square highlight, last-move highlight, check highlight
- Promotion picker
- Move list (SAN), game-over banner (mate, stalemate, draw type)
- New game (choose color: white, black, random), difficulty selector
- Undo (takes back a full move pair against the AI)
- Resign and offer draw (engine accepts based on eval)
- Settings: board theme, sound on/off, window size; saved to the platform config directory

**Nice to have (v1.x)**

- Captured-pieces tray, optional clocks, FEN copy and paste, PGN save
- Sounds for move, capture, check
- Move animation

**Assets**

- Piece sprites: use a CC0 or clearly permissively licensed set (verify the license before bundling), or render your own from SVG. Do not copy sets with unclear licensing.
- Font: an OFL-licensed font (for example Inter or Roboto) bundled with the app.
- Assets are loaded from a resources folder next to the executable (or inside the .app bundle on macOS); the CMake install step copies them.

## 7. Repository layout

```
chess/
  CMakeLists.txt
  CMakePresets.json
  AGENTS.md              # rules for the coding agent (section 11)
  docs/SPEC.md           # this document
  cmake/                 # packaging and helper modules
  src/
    core/                # board, movegen, rules, fen, pgn
    engine/              # eval, search, tt, time management
    app/                 # raylib GUI, game controller, settings
  tests/
    core/  engine/  data/   # perft suites, FEN test positions
  assets/                # pieces, fonts, sounds
  packaging/             # icons, NSIS and AppImage config, macOS plist
  .github/workflows/     # CI and release
```

Targets: `chess_core` (static lib), `chess_engine` (static lib), `chess_app` (executable), `chess_tests`.

## 8. Testing strategy

**Perft is the oracle for move generation.** Node counts for these positions are well known; any mismatch means a bug.

| Position | FEN | Expected perft(1..n) |
| --- | --- | --- |
| Start | rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 | 20, 400, 8902, 197281, 4865609 |
| Kiwipete | r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - | 48, 2039, 97862, 4085603 |
| Position 3 | 8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - | 14, 191, 2812, 43238 |
| Position 4 | r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1 | 6, 264, 9467, 422333 |
| Position 5 | rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8 | 44, 1486, 62379, 2103487 |
| Position 6 | r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10 | 46, 2079, 89890, 3894594 |

Verify these against the Chess Programming Wiki’s perft results page before relying on them, in case of a transcription slip.

**Other tests**

- Unit tests: FEN round-trip, make and unmake restores hash and state exactly, repetition and fifty-move detection, SAN generation, promotion and en-passant edge cases.
- Search tests: mate-in-1, mate-in-2 and mate-in-3 puzzles must be found; stalemate must be avoided when winning; no illegal moves ever returned.
- Sanitizer builds (`-fsanitize=address,undefined`) run in CI on Linux and macOS.
- **Strength tests**: self-play new versus old build (for example with cutechess-cli), and optionally against a skill-limited Stockfish. A change is kept only if it does not lose.
- GUI is kept thin and covered by a manual checklist per release.

## 9. Packaging and installers

Installers must be built **on each target OS**, so CI does the cross-platform work; your Mac builds only the macOS package locally.

- **macOS**: build `Chess.app` (bundle with Info.plist, icon, resources), package as a .dmg with CPack (DragNDrop). Build arm64 on Apple Silicon; a universal binary is possible with `CMAKE_OSX_ARCHITECTURES="arm64;x86_64"`.
- **Windows**: MSVC build, CPack NSIS generator for a standard installer .exe (Start Menu shortcut, uninstaller). Also publish a portable .zip.
- **Linux**: AppImage (via linuxdeploy) as the main artifact, plus a .tar.gz. A .deb via CPack is optional.
- **Signing**: v1 ships unsigned. Expect a Gatekeeper warning on macOS (right-click, Open) and SmartScreen on Windows. Notarization needs a paid Apple Developer account and can be added later; Windows signing needs a certificate. Document the first-run steps in the README.
- **Release flow**: tag `vX.Y.Z`, GitHub Actions builds all three, uploads artifacts to a GitHub Release.
- **CI dependencies on Linux**: X11 and OpenGL development packages are needed to build raylib.

## 10. Milestones

Each milestone has an acceptance test. Do not start the next until the current one passes.

| # | Milestone | Done when |
| --- | --- | --- |
| M0 | Project skeleton | CMake presets build; hello-world raylib window; GTest runs; CI green on 3 OSes |
| M1 | Board and FEN | FEN parse and write round-trips; board printed correctly in tests |
| M2 | Move generation | All perft positions above pass to the listed depths |
| M3 | Rules | Mate, stalemate, fifty-move, threefold, insufficient-material tests pass |
| M4 | Basic search | Negamax alpha-beta finds mate-in-1 and mate-in-2; never plays illegally |
| M5 | Playable GUI | Human vs engine, click and drag, highlights, promotion, game-over banner |
| M6 | Search strength | Quiescence, ordering, TT, tapered eval; beats the M4 build clearly in self-play |
| M7 | App polish | Difficulty levels, undo, move list, settings persistence, sounds, themes |
| M8 | Packaging | Installers for all 3 OSes produced by CI from a tag; install and launch verified on each |
| M9 | v1.0 release | README, license, screenshots, release notes |

Suggested v1.1: UCI mode (so the engine can be tested in other GUIs), opening book, PGN save and load, analysis bar.

## 11. Working with Muse Glimmer (agent workflow)

A local model works best with small, verifiable steps.

- Put an `AGENTS.md` in the repo root with: language and standard, build and test commands, code style, the rule “never change tests to make them pass”, and the layer dependency rules from section 4.
- One milestone per session, split into tasks of roughly one file or one function group, each with its test written first.
- Always give the agent the failing test output and let it iterate until green; commit after every green step so you can roll back.
- Use perft and mate puzzles as the objective gate. Do not accept “looks right” for movegen.
- Pin library versions (raylib, GoogleTest) in CMake so the model cannot guess outdated APIs; paste the relevant API snippets into the prompt for raylib calls.
- You review every diff for: undefined behavior, ownership and lifetime issues, and layer violations.
- Keep the GUI as thin as possible; most agent mistakes are cheapest to catch in the headless engine.

## 12. Rust port plan

- Mirror the module boundaries: `core`, `engine`, `app` become crates in a Cargo workspace.
- Port in this order: core with perft tests, then engine, then GUI. Reuse the same FENs, perft numbers and mate puzzles as test vectors.
- Compare node counts and best moves against the C++ build for a set of fixed positions at fixed depth; they should match exactly for deterministic search settings.
- GUI options for the port: macroquad (closest to raylib) or egui. Packaging: cargo-dist or cargo-packager, or the same CI approach.
- Benchmark both (perft speed and nodes per second) for an honest C++ versus Rust comparison.

## 13. Risks and mitigations

- **Movegen bugs**: mitigated by perft from day one.
- **Local model drift or hallucinated APIs**: pinned versions, tests as the gate, small tasks.
- **Cross-platform packaging surprises**: set up CI and a minimal installer at M0 and M8 early; do not leave packaging until the end.
- **Asset licensing**: choose permissive assets up front and record their licenses in the repo.
- **Scope creep**: the v1 list in section 3 is the boundary.

## 14. Assumptions to confirm

- raylib is acceptable as the GUI choice (chosen for simplicity and stability).
- Unsigned installers are fine for v1.
- Working title and app icon are still to be decided.
- Target engine strength is roughly club level (about 1800 to 2200 Elo), which is realistic for a hand-written alpha-beta engine with the features in section 5.2.
