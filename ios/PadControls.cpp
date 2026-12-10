#include "PadControls.h"

namespace openbf2142 {

namespace {

constexpr const char* kPad = "IDFGameController_0";

std::string axis(const char* input, int axisNumber, bool inverted)
{
	return std::string("ControlMap.addAxisToAxisMapping ") + input + " " + kPad + " IDAxis_" + std::to_string(axisNumber)
		+ (inverted ? " 1" : " 0") + " 1\n";
}

// once: one press each time (10000), else while held (0), as Controls.con.
std::string button(const char* input, int buttonNumber, bool once)
{
	return std::string("ControlMap.addButtonToTriggerMapping ") + input + " " + kPad + " IDButton_"
		+ std::to_string(buttonNumber) + (once ? " 10000" : " 0") + " 1\n";
}

} // namespace

std::string padControlsScript(const std::string& existing)
{
	if (existing.find("IDFGameController") != std::string::npos) {
		return std::string();
	}
	std::string s;
	// Looking: every seat's map falls back to this one for it, as the mouse's.
	s += "ControlMap.create defaultPlayerInputControlMap\n";
	s += axis("c_PIMouseLookX", 3, false);
	s += axis("c_PIMouseLookY", 4, false);

	for (const char* map : {"InfantryPlayerInputControlMap", "LandPlayerInputControlMap", "AirPlayerInputControlMap",
			 "HelicopterPlayerInputControlMap", "SeaPlayerInputControlMap"}) {
		const bool onFoot = std::string(map) == "InfantryPlayerInputControlMap";
		s += std::string("ControlMap.create ") + map + "\n";
		s += axis("c_PIThrottle", 1, true); // the stick's up is negative
		s += axis("c_PIYaw", 0, false);
		s += button("c_PIFire", 11, false);
		s += button("c_PIAltFire", 10, false);
		s += button("c_PIUse", 3, true);
		s += button("c_PIToggleWeapon", 5, true);
		if (onFoot) {
			s += button("c_PIAction", 0, true);
			s += button("c_PICrouch", 1, false);
			s += button("c_PIReload", 2, true);
			s += button("c_PILie", 4, false);
			s += button("c_PISprint", 8, false);
			s += button("c_PIToggleFireRate", 9, true);
		} else {
			s += button("c_PIFlareFire", 4, true);
			s += button("c_PIToggleCamera", 9, true);
		}
	}

	s += "ControlMap.create defaultGameControlMap\n";
	s += button("c_GIShowScoreboard", 6, false);
	s += button("c_GIRadioComm", 12, false);
	s += button("c_GIMapSize", 13, true);
	s += button("c_GIEnter", 14, true);
	s += button("c_GITacticalComm", 15, false);
	return s;
}

} // namespace openbf2142
