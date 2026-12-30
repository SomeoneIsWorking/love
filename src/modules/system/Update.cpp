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

#include "Update.h"

#ifdef LOVE_IOS

namespace love
{
namespace system
{

bool getUpdateState(UpdateState &) { return false; }
void checkForUpdate(const std::string &, bool) {}
void prepareUpdate() {}
void restartForUpdate() {}
void confirmStarted() {}

} // system
} // love

bool love_update_startup(int, char **, int *) { return false; }
int love_update_finish(int code) { return code; }

#else

#include "self_update/self_update.h"

#include <SDL3/SDL.h>

#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <vector>

namespace
{

struct Package
{
	self_update::Options options;
	std::unique_ptr<self_update::Updater> updater;
	bool described = false;
};

// Never freed: a check may still run on its own thread while the program ends.
Package &package()
{
	static Package *kept = new Package();
	return *kept;
}

std::string descriptionPath()
{
#ifdef LOVE_ANDROID
	return "update.txt";
#else
	const char *base = SDL_GetBasePath();
	return std::string(base != nullptr ? base : "") + "update.txt";
#endif
}

bool readDescription(self_update::Options &options)
{
	size_t size = 0;
	void *data = SDL_LoadFile(descriptionPath().c_str(), &size);
	if (data == nullptr)
	{
		SDL_ClearError();
		return false;
	}
	std::istringstream lines(std::string(static_cast<const char *>(data), size));
	SDL_free(data);

	for (std::string line; std::getline(lines, line);)
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		const size_t space = line.find(' ');
		if (space == std::string::npos)
			continue;
		const std::string name = line.substr(0, space), value = line.substr(space + 1);
		if (name == "product") options.product = value;
		else if (name == "repository") options.repository = value;
		else if (name == "version") options.version = value;
		else if (name == "asset") options.asset = value;
		else if (name == "program") options.program = value;
		else if (name == "key") options.keys.push_back(value);
		else if (name == "api") options.api = value;
	}
	// Only the maker of a package writes the file.
	options.release_build = true;
	return !options.product.empty() && !options.repository.empty() && !options.version.empty()
		&& !options.asset.empty() && !options.keys.empty();
}

const char *nameOf(self_update::Step step)
{
	switch (step)
	{
	case self_update::Step::Idle: return "idle";
	case self_update::Step::Checking: return "checking";
	case self_update::Step::Current: return "current";
	case self_update::Step::Available: return "available";
	case self_update::Step::Downloading: return "downloading";
	case self_update::Step::Preparing: return "preparing";
	case self_update::Step::Ready: return "ready";
	case self_update::Step::Failed: return "failed";
	}
	return "idle";
}

// What an AppImage's own AppRun puts before the player's words, --fused and the game in the mount, comes from the next one again.
std::vector<char *> playersWords(int argc, char **argv)
{
	std::vector<char *> words(argv, argv + argc);
#ifdef LOVE_LINUX
	const char *mount = SDL_getenv("APPDIR");
	if (mount != nullptr && argc > 2 && std::strcmp(argv[1], "--fused") == 0 && std::strncmp(argv[2], mount, std::strlen(mount)) == 0)
		words.erase(words.begin() + 1, words.begin() + 3);
#endif
	return words;
}

} // anonymous namespace

namespace love
{
namespace system
{

bool getUpdateState(UpdateState &state)
{
	const Package &own = package();
	if (!own.described)
		return false;
	state.version = own.options.version;
	if (!own.updater)
		return true;
	const self_update::Status status = own.updater->status();
	state.step = nameOf(status.step);
	state.newest = status.newest;
	state.notes = status.notes;
	state.error = status.error;
	state.refusal = status.installable ? "" : status.not_installable;
	state.returnedFrom = status.returned_from;
	state.fraction = status.fraction;
	return true;
}

void checkForUpdate(const std::string &folder, bool quiet)
{
	Package &own = package();
	if (!own.described)
		return;
	if (!own.updater)
	{
		own.options.state_dir = std::filesystem::path(std::u8string(folder.begin(), folder.end()));
		own.updater = std::make_unique<self_update::Updater>(own.options);
	}
	if (quiet)
		own.updater->check_quietly();
	else
		own.updater->check_now();
}

void prepareUpdate()
{
	if (package().updater)
		package().updater->update();
}

void restartForUpdate()
{
	if (package().updater)
		package().updater->restart_when_closed();
}

void confirmStarted()
{
	if (package().described)
		self_update::confirm_started();
}

} // system
} // love

bool love_update_startup(int argc, char **argv, int *code)
{
	Package &own = package();
	own.described = readDescription(own.options);
	if (!own.described)
		return false;
#ifdef LOVE_ANDROID
	if (!self_update::attach_android(SDL_GetAndroidJNIEnv(), SDL_GetAndroidActivity()))
	{
		own.described = false;
		return false;
	}
#endif
	std::vector<char *> words = playersWords(argc, argv);
	const std::optional<int> ends = self_update::startup(static_cast<int>(words.size()), words.data(), own.options.version);
	if (ends)
		*code = *ends;
	return ends.has_value();
}

int love_update_finish(int code)
{
	return package().described ? self_update::finish(code) : code;
}

#endif // LOVE_IOS
