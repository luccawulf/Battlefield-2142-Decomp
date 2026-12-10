#include "IosInput.h"

#include "Input/GameControllers.h"
#include "PadPointer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace openbf2142 {

namespace {

// The pad pointer's events carry this mouse, so a real mouse can be told apart.
constexpr SDL_MouseID kPadMouse = 0x0B2142;
constexpr int kLogLines = 80;

} // namespace

bool IosInput::log()
{
	if (m_logged >= kLogLines) {
		return false;
	}
	if (++m_logged == kLogLines) {
		std::printf("[input] (no more input lines in this log)\n");
		return false;
	}
	return true;
}

void IosInput::translate(SDL_Event& event)
{
	switch (event.type) {
	case SDL_EVENT_KEY_DOWN:
	case SDL_EVENT_KEY_UP: {
		const bool down = event.type == SDL_EVENT_KEY_DOWN;
		if (event.key.scancode == SDL_SCANCODE_PERIOD && ((event.key.mod & SDL_KMOD_GUI) || (!down && m_periodIsEsc))) {
			m_periodIsEsc = down;
			event.key.scancode = SDL_SCANCODE_ESCAPE;
			event.key.key = SDLK_ESCAPE;
			event.key.mod = SDL_KMOD_NONE;
			if (down && log()) {
				std::printf("[input] Command-period: Esc\n");
			}
		} else if (down && !event.key.repeat && log()) {
			std::printf("[input] key %s (mod 0x%x)\n", SDL_GetScancodeName(event.key.scancode),
				static_cast<unsigned>(event.key.mod));
		}
		break;
	}
	case SDL_EVENT_MOUSE_MOTION:
		if (event.motion.which != kPadMouse) {
			PadPointer& p = padPointer();
			if (p.visible && log()) {
				std::printf("[input] the mouse moved: pad pointer hidden\n");
			}
			p.visible = false;
			if (!SDL_GetWindowRelativeMouseMode(m_window)) {
				int w = 1, h = 1;
				SDL_GetWindowSize(m_window, &w, &h);
				p.x = std::clamp(event.motion.x / static_cast<float>(w), 0.0f, 1.0f);
				p.y = std::clamp(event.motion.y / static_cast<float>(h), 0.0f, 1.0f);
			}
		}
		break;
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	case SDL_EVENT_MOUSE_BUTTON_UP:
		if (event.button.button == SDL_BUTTON_LEFT && event.button.down) {
			m_clicked = true;
		}
		if (log()) {
			std::printf("[input] mouse button %d %s (%s, relative %s)\n", event.button.button, event.button.down ? "down" : "up",
				event.button.which == kPadMouse ? "pad" : event.button.which == SDL_TOUCH_MOUSEID ? "touch" : "mouse",
				SDL_GetWindowRelativeMouseMode(m_window) ? "on" : "off");
		}
		break;
	case SDL_EVENT_FINGER_DOWN:
		m_clicked = true;
		break;
	case SDL_EVENT_TEXT_INPUT:
		if (log()) {
			std::printf("[input] typed %zu bytes\n", event.text.text ? std::strlen(event.text.text) : size_t(0));
		}
		break;
	case SDL_EVENT_SCREEN_KEYBOARD_SHOWN:
	case SDL_EVENT_SCREEN_KEYBOARD_HIDDEN:
		if (log()) {
			std::printf("[input] on-screen keyboard %s\n", event.type == SDL_EVENT_SCREEN_KEYBOARD_SHOWN ? "shown" : "hidden");
		}
		break;
	default:
		break;
	}
}

bool IosInput::restartText(const void* focus)
{
	const bool restart = focus && (focus != m_lastFocus || m_clicked);
	if (focus != m_lastFocus && log()) {
		std::printf("[input] menu text box %s\n", focus ? "focused: typing on" : "unfocused: typing off");
	}
	m_lastFocus = focus;
	m_clicked = false;
	return restart;
}

void IosInput::pushKey(bool down)
{
	SDL_Event event {};
	event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
	event.key.windowID = SDL_GetWindowID(m_window);
	event.key.scancode = SDL_SCANCODE_ESCAPE;
	event.key.key = SDLK_ESCAPE;
	event.key.down = down;
	SDL_PushEvent(&event);
}

void IosInput::pushMotion(float x, float y, float dx, float dy)
{
	SDL_Event event {};
	event.type = SDL_EVENT_MOUSE_MOTION;
	event.motion.windowID = SDL_GetWindowID(m_window);
	event.motion.which = kPadMouse;
	event.motion.x = x;
	event.motion.y = y;
	event.motion.xrel = dx;
	event.motion.yrel = dy;
	SDL_PushEvent(&event);
}

void IosInput::pushButton(uint8_t button, bool down, float x, float y)
{
	SDL_Event event {};
	event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
	event.button.windowID = SDL_GetWindowID(m_window);
	event.button.which = kPadMouse;
	event.button.button = button;
	event.button.down = down;
	event.button.clicks = 1;
	event.button.x = x;
	event.button.y = y;
	SDL_PushEvent(&event);
}

void IosInput::padFrame(dice::hfe::input::GameControllers* pads, bool pointerWanted)
{
	const uint64_t now = SDL_GetTicksNS();
	const float seconds = m_lastFrame ? std::min(0.1f, static_cast<float>(now - m_lastFrame) / 1e9f) : 0.0f;
	m_lastFrame = now;
	if (m_releaseEsc) {
		pushKey(false);
		m_releaseEsc = false;
	}
	PadPointer& p = padPointer();
	int slot = -1;
	for (int i = 0; pads && i < dice::hfe::input::GameControllers::kMaxDevices; ++i) {
		if (pads->device(i).connected) {
			slot = i;
			break;
		}
	}
	if (slot != m_padSlot) {
		m_padSlot = slot;
		m_aWasDown = m_bWasDown = m_menuWasDown = false;
		if (slot >= 0 && log()) {
			std::printf("[input] controller %s: %s (%d buttons)\n", dice::hfe::input::GameControllers::deviceName(slot).c_str(),
				pads->device(slot).name.c_str(), pads->buttonCount(slot));
		}
	}
	int w = 1, h = 1;
	SDL_GetWindowSize(m_window, &w, &h);
	float x = p.x * static_cast<float>(w), y = p.y * static_cast<float>(h);
	const auto release = [&](bool& held, uint8_t button) {
		if (held) {
			pushButton(button, false, x, y);
			held = false;
		}
	};
	if (slot < 0) {
		p.visible = false;
		release(m_leftHeld, SDL_BUTTON_LEFT);
		release(m_rightHeld, SDL_BUTTON_RIGHT);
		return;
	}

	// Menu (start): Esc, pressed this frame and let go the next.
	const bool menu = pads->down(slot, 7);
	if (menu && !m_menuWasDown) {
		pushKey(true);
		m_releaseEsc = true;
		if (log()) {
			std::printf("[input] controller Menu: Esc\n");
		}
	}
	m_menuWasDown = menu;

	const bool a = pads->down(slot, 0), b = pads->down(slot, 1);
	if (!pointerWanted) {
		p.visible = false;
		release(m_leftHeld, SDL_BUTTON_LEFT);
		release(m_rightHeld, SDL_BUTTON_RIGHT);
		m_aWasDown = a;
		m_bWasDown = b;
		return;
	}
	// The left stick: faster the further it leans (squared), up to 800 points a second.
	const float sx = pads->axis(slot, 0), sy = pads->axis(slot, 1);
	const float lean = std::min(1.0f, std::hypot(sx, sy));
	if (lean > 0) {
		const float speed = 800.0f * lean * seconds;
		const float nx = std::clamp(x + sx * speed, 0.0f, static_cast<float>(w - 1));
		const float ny = std::clamp(y + sy * speed, 0.0f, static_cast<float>(h - 1));
		if (!p.visible && log()) {
			std::printf("[input] pad pointer shown\n");
		}
		p.visible = true;
		pushMotion(nx, ny, nx - x, ny - y);
		x = nx;
		y = ny;
		p.x = x / static_cast<float>(w);
		p.y = y / static_cast<float>(h);
	}
	if (a && !m_aWasDown) {
		p.visible = true;
		pushButton(SDL_BUTTON_LEFT, true, x, y);
		m_leftHeld = true;
	} else if (!a) {
		release(m_leftHeld, SDL_BUTTON_LEFT);
	}
	if (b && !m_bWasDown) {
		p.visible = true;
		pushButton(SDL_BUTTON_RIGHT, true, x, y);
		m_rightHeld = true;
	} else if (!b) {
		release(m_rightHeld, SDL_BUTTON_RIGHT);
	}
	m_aWasDown = a;
	m_bWasDown = b;
}

} // namespace openbf2142
