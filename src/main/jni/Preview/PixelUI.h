#pragma once

struct ImGuiIO;

namespace PixelUI {
void Initialize(ImGuiIO& io);
void ResetTouch();
void Draw(float bottomInset = 0.0f);
}
