#include "version.hpp"

#include <string>

#include <raylib.h>

int main() {
  constexpr int kWindowSize = 640;
  constexpr int kSquareSize = kWindowSize / 8;

  const std::string title{"Chess "};
  const std::string window_title{title + std::string{chess::version()}};

  InitWindow(kWindowSize, kWindowSize, window_title.c_str());
  SetTargetFPS(60);

  const Color light_square{240, 217, 181, 255};
  const Color dark_square{181, 136, 99, 255};

  while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
    BeginDrawing();
    ClearBackground(RAYWHITE);

    for (int row = 0; row < 8; ++row) {
      for (int col = 0; col < 8; ++col) {
        const Color square_color =
            ((row + col) % 2 == 0) ? light_square : dark_square;
        DrawRectangle(col * kSquareSize, row * kSquareSize, kSquareSize,
                      kSquareSize, square_color);
      }
    }

    EndDrawing();
  }

  CloseWindow();
  return 0;
}
