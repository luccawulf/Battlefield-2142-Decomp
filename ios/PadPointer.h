// The iOS app's controller pointer (ios/IosInput.cpp moves it): the left
// stick moves it over the menus and the in-game pointer screens, A clicks, B
// right-clicks. iOS draws no system cursor for a controller, so the menu's
// frame gets a small arrow drawn over it while the pad was the last to move.
#pragma once

#include "UI/MenuDraw.h"

#include <memory>
#include <utility>

namespace openbf2142 {

struct PadPointer {
	bool visible = false; // the pad moved it last (a mouse or touch hides it)
	float x = 0.5f, y = 0.5f; // 0..1 across the window
};

inline PadPointer& padPointer()
{
	static PadPointer pointer;
	return pointer;
}

// The frame with the arrow over it, while the pointer is the pad's.
inline dice::hfe::ui::MenuFrame withPadPointer(dice::hfe::ui::MenuFrame frame)
{
	const PadPointer& p = padPointer();
	if (!p.visible) {
		return frame;
	}
	using dice::hfe::ui::MenuBatch;
	using dice::hfe::ui::MenuImage;
	using dice::hfe::ui::MenuVertex;
	static const std::shared_ptr<const MenuImage> white = [] {
		auto image = std::make_shared<MenuImage>();
		image->width = image->height = 1;
		image->rgba = {255, 255, 255, 255};
		return std::shared_ptr<const MenuImage>(std::move(image));
	}();
	// An arrow, tip at the pointer: its head and its tail, in stage pixels.
	static const float kArrow[][2] = {{0, 0}, {0, 19}, {13, 13}, {4, 12}, {8, 11}, {13, 21}, {4, 12}, {13, 21}, {9, 23}};
	const float scale = frame.width / 1024.0f;
	const float tipX = p.x * frame.width, tipY = p.y * frame.height;
	MenuBatch batch;
	batch.image = white;
	const auto add = [&](float dx, float dy, float grow, float shade) {
		for (const auto& point : kArrow) {
			MenuVertex v {};
			v.x = tipX + (point[0] * grow + dx) * scale;
			v.y = tipY + (point[1] * grow + dy) * scale;
			v.u = v.v = 0.5f;
			v.mult[0] = v.mult[1] = v.mult[2] = shade;
			v.mult[3] = 1;
			batch.vertices.push_back(v);
		}
	};
	add(-1.5f, -2.0f, 1.25f, 0.0f); // a dark edge under it
	add(0, 0, 1.0f, 1.0f);
	frame.batches.push_back(std::move(batch));
	return frame;
}

} // namespace openbf2142
