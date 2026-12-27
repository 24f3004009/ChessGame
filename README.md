# Chess

A local, two-player chess game in C++17 and SFML 3.1. White starts at the
bottom of the board. Both players use the same mouse and keyboard.

## Run locally

Use a C++17 compiler, Git, and CMake 3.28 or newer. The first configuration
downloads SFML and its dependencies. No network connection is needed to play.

- **Visual Studio (Windows):** Install the Desktop development with C++ workload
  with CMake tools. Open the repository folder, wait for configuration, select
  the **main** executable and press **Ctrl+F5**.
- **VS Code:** Install CMake Tools and a C++ toolchain. Open the repository,
  choose **CMake: Configure**, select your compiler, then **CMake: Build**.
  Choose **main** as the launch target and use **CMake: Run Without Debugging**.
- **Linux:** Install the development packages for SFML before configuring.
  See the [Ubuntu package list](.github/workflows/ci.yml) in CI.

The executable is in the build directory under `bin` (or `bin/Debug` or
`bin/Release` for multi-configuration generators). Keep the adjacent `assets`
folder with it. The build copies [the chess pieces](assets/pieces) and the
Tuffy font from SFML's tennis example.

## Play

- Click a piece, then a highlighted destination. Dots indicate open squares
  and rings indicate occupied capture squares. The last move is highlighted.
- Click the selected piece again, right-click, or press **Esc** to cancel.
- To castle, move the king two squares. To promote, click a piece in the
  picker or press **Q**, **R**, **B**, or **N**.
- **U** takes back one move, including after the game ends. **R** starts
  a new game when the promotion picker is closed.

The game enforces king safety, castling, en passant and promotion. It detects
checkmate, stalemate and common insufficient-material draws. For local play,
threefold repetition and the 50-move rule trigger a draw automatically.

## Code and tests

Headers live in [include](include) and implementations in [src](src).

- [Piece](include/Piece.hpp) stores type, color, square and movement state.
  It computes legal moves against the supplied board, including king safety.
- [Board](include/Board.hpp) owns the pieces, turn and special-move state.
  Use `board.at('e', 2)` or `board.at(52)` to look up a piece on e2.
  Empty and out-of-range squares return `nullptr`.
- [Chess](include/Chess.hpp) handles move history, undo and game results.
- [Game](include/Game.hpp) handles SFML rendering and input.

With
`BUILD_TESTING` enabled (the default), build all targets and run
`chess_rules_test` in your IDE's CTest integration. The [tests](tests/ChessTests.cpp)
check the opening move tree, special moves, undo and game endings.

## License

The source code is dual licensed under Public Domain and MIT - choose whichever you prefer.
