// OpenBF2142's start-up on iOS/iPadOS (ios/README.md).
//
// An iOS app gets no command line, so the options come from
// Documents/OpenBF2142-options.txt (written with the defaults the first time),
// and the engine's console tables (symbols/) come from inside the app.
#pragma once

namespace openbf2142 {

// Replaces argc/argv with the program's name and the options file's
// arguments, makes Documents the working folder (demos, online.cfg), and
// checks that the game's files are there. False (after telling the player
// what is missing) when the game can't start.
bool prepareLaunch(int& argc, char**& argv);

// The log's first lines: the app's version and build, the device and the
// options file.
void printLaunchInfo();

} // namespace openbf2142
