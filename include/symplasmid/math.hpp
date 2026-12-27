#pragma once

namespace symplasmid {
struct Pos {
  int x, y;
};

struct Size {
  int w, h;
};

struct Rect : Pos, Size {};

}; // namespace symplasmid