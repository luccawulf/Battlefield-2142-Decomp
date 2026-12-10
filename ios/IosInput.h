// The iOS app's input additions (ios/README.md), called from
// src/Main/Viewer.cpp's frame loop:
// - Command-period is Esc (iPad keyboards have no Esc key; it is iPadOS's
//   usual stand-in), and so is the controller's Menu button.
// - The controller's left stick moves a pointer over the menus and the
//   in-game pointer screens (PadPointer.h); A clicks, B right-clicks.
// - The hidden text field behind typing (and the on-screen keyboard without
//   a hardware one) follows the menu's focused text box, so clicking a box
//   brings typing back after the keyboard was put away.
// - The first input events are logged, for checking a device test.
#pragma once

#include <SDL3/SDL.h>

#include <cstdint>

namespace dice::hfe::input {
class GameControllers;
}

namespace openbf2142 {

class IosInput {
public:
	explicit IosInput(SDL_Window* window) : m_window(window) {}

	// Every event, before the viewer reads it.
	void translate(SDL_Event& event);
	// After the frame's events: the pad's pointer, clicks and Menu button,
	// pushed as events for the next frame. `pointerWanted`: a menu or an
	// in-game pointer screen is up.
	void padFrame(dice::hfe::input::GameControllers* pads, bool pointerWanted);
	// The menu's focused text box this frame (nullptr for none): true when
	// typing should be started again, because the focus moved to a box or
	// a click landed while one has it.
	bool restartText(const void* focus);

private:
	void pushKey(bool down);
	void pushMotion(float x, float y, float dx, float dy);
	void pushButton(uint8_t button, bool down, float x, float y);
	bool log(); // false once enough lines were logged

	SDL_Window* m_window;
	uint64_t m_lastFrame = 0;
	int m_logged = 0;
	bool m_periodIsEsc = false;
	bool m_releaseEsc = false;
	bool m_menuWasDown = false;
	bool m_aWasDown = false, m_bWasDown = false;
	bool m_leftHeld = false, m_rightHeld = false;
	int m_padSlot = -1;
	const void* m_lastFocus = nullptr;
	bool m_clicked = false;
};

} // namespace openbf2142
