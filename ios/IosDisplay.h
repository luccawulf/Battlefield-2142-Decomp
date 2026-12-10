// The iOS app's resolution (ios/README.md). The window is always the whole
// screen; what changes is how many pixels it is drawn with. The video
// options list the screen's size in points (an iPad Pro 10.5: 1112 x 834)
// and its full pixels (2224 x 1668); choosing the larger draws at full
// resolution (Window::setSize in src/Main/Viewer.cpp).
#pragma once

struct SDL_Window;

namespace openbf2142 {

// Draws the window at the screen's full pixels (true) or its size in points
// (false), from the next frame. False when the window's Metal view isn't found.
bool setFullResolution(SDL_Window* window, bool full);

} // namespace openbf2142
