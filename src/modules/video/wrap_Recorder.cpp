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

#include "wrap_Recorder.h"

namespace love
{
namespace video
{

Recorder *luax_checkrecorder(lua_State *L, int idx)
{
	return luax_checktype<Recorder>(L, idx);
}

int w_Recorder_isDue(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	luax_pushboolean(L, t->isDue(luaL_checknumber(L, 2)));
	return 1;
}

int w_Recorder_addImage(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	auto image = luax_checktype<love::image::ImageData>(L, 2);
	double time = luaL_checknumber(L, 3);
	bool taken = false;
	luax_catchexcept(L, [&]() { taken = t->addImage(image, time); });
	luax_pushboolean(L, taken);
	return 1;
}

int w_Recorder_addSound(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	auto sound = luax_checktype<love::sound::SoundData>(L, 2);
	luax_catchexcept(L, [&]() { t->addSound(sound); });
	return 0;
}

int w_Recorder_clear(lua_State *L)
{
	luax_checkrecorder(L, 1)->clear();
	return 0;
}

int w_Recorder_hold(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	bool any = false;
	luax_catchexcept(L, [&]() { any = t->hold(); });
	luax_pushboolean(L, any);
	return 1;
}

int w_Recorder_getDuration(lua_State *L)
{
	lua_pushnumber(L, luax_checkrecorder(L, 1)->getDuration());
	return 1;
}

int w_Recorder_getImage(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	double time = luaL_checknumber(L, 2);
	love::filesystem::FileData *data = nullptr;
	luax_catchexcept(L, [&]() { data = t->getImage(time); });
	if (data == nullptr)
	{
		lua_pushnil(L);
		return 1;
	}
	luax_pushtype(L, data);
	data->release();
	return 1;
}

int w_Recorder_getSound(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	love::sound::SoundData *data = nullptr;
	luax_catchexcept(L, [&]() { data = t->getSound(); });
	if (data == nullptr)
	{
		lua_pushnil(L);
		return 1;
	}
	luax_pushtype(L, data);
	data->release();
	return 1;
}

int w_Recorder_save(lua_State *L)
{
	Recorder *t = luax_checkrecorder(L, 1);
	std::string path = luax_checkstring(L, 2);
	luax_catchexcept(L, [&]() { t->save(path); });
	return 0;
}

static const luaL_Reg w_Recorder_functions[] =
{
	{ "isDue", w_Recorder_isDue },
	{ "addImage", w_Recorder_addImage },
	{ "addSound", w_Recorder_addSound },
	{ "clear", w_Recorder_clear },
	{ "hold", w_Recorder_hold },
	{ "getDuration", w_Recorder_getDuration },
	{ "getImage", w_Recorder_getImage },
	{ "getSound", w_Recorder_getSound },
	{ "save", w_Recorder_save },
	{ 0, 0 }
};

extern "C" int luaopen_recorder(lua_State *L)
{
	return luax_register_type(L, &Recorder::type, w_Recorder_functions, nullptr);
}

} // video
} // love
