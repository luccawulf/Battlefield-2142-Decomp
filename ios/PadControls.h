// The iOS app's default controller layout (ios/README.md). BF2142's own
// Settings/Controls.con binds keyboard, mouse and a flight stick only, so a
// pad does nothing until bound on the controls page. When a profile's
// controls name no game controller, this layout is added as the secondary
// bindings (slot 1), beside the keyboard's and mouse's primary ones; the
// controls page can change it and the profile then keeps the player's own.
//
//   left stick      move (in vehicles: throttle and steering)
//   right stick     look and aim
//   right trigger   fire                left trigger   zoom / alternative fire
//   A               jump                B              crouch (held)
//   X               reload              Y              enter / leave a vehicle
//   left shoulder   lie down (on foot), flares (in vehicles)
//   right shoulder  next weapon
//   left stick click  sprint (held)     right stick click  fire mode (on foot), camera (in vehicles)
//   View (back)     scoreboard (held)   Menu (start)   the Esc menu (ios/IosInput.cpp)
//   D-pad up        radio (held)        D-pad left     squad and commander menu (held)
//   D-pad right     big map             D-pad down     deployment screen
//
// Buttons as GameControllers numbers them on iOS: 0 A, 1 B, 2 X, 3 Y, 4 LB,
// 5 RB, 6 View, 7 Menu, 8 and 9 the stick clicks, 10 LT, 11 RT
// (SdlGameControllers.cpp), then the D-pad's 12 up, 13 right, 14 down, 15 left.
#pragma once

#include <string>

namespace openbf2142 {

// The ControlMap lines to run for a profile whose controls are `existing`
// (ControlMaps::script()); empty when they already bind a game controller.
std::string padControlsScript(const std::string& existing);

} // namespace openbf2142
