/**
 * Copyright (c) 2006-2026 LOVE Development Team
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 **/

#ifndef LOVE_SYSTEM_UPDATE_H
#define LOVE_SYSTEM_UPDATE_H

#include "common/config.h"

#include <string>

// A packaged game that finds and installs its own new versions, by the self-update library. The package says how in a text file named
// update.txt, beside the program (Windows), in bin (Linux), in Resources (macOS) or among the assets (Android), a "name value" a line:
//
//   product Name            the name signed lists give the game
//   repository Owner/Name   on GitHub
//   version 1.2.3
//   asset File.zip          this system's package in a release, without a version in its name
//   program Game.exe        the program inside a ZIP
//   key RWQ...              a public key of minisign's; one line for each that may have signed a release
//   api http://127.0.0.1:1  where releases are read instead of GitHub, for a trial on this computer
//
// Without the file nothing is ever asked or replaced.
namespace love
{
namespace system
{

struct UpdateState
{
	// "idle", "checking", "current", "available", "downloading", "preparing", "ready" or "failed".
	const char *step = "idle";
	std::string version;
	std::string newest;
	std::string notes;
	std::string error;
	// Why this copy cannot replace itself; empty when it can.
	std::string refusal;
	// The version that did not start and was replaced by this one again.
	std::string returnedFrom;
	double fraction = 0.0;
};

// False when the package has no update.txt.
bool getUpdateState(UpdateState &state);

// `folder` exists and keeps the day of the last check. A quiet check asks once a day at most and says nothing when it fails.
void checkForUpdate(const std::string &folder, bool quiet);

// Downloads and prepares the newest version, up to "ready".
void prepareUpdate();

// The game closes after this, and the new version starts. On Android the system asks the player.
void restartForUpdate();

// The game's pictures are on the screen: the version before this one may go.
void confirmStarted();

} // system
} // love

// The first and the last call of main. startup returns true when the program ends at once with `code`.
extern "C" LOVE_EXPORT bool love_update_startup(int argc, char **argv, int *code);
extern "C" LOVE_EXPORT int love_update_finish(int code);

#endif // LOVE_SYSTEM_UPDATE_H
