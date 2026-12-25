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

#include "wrap_GameBoyChip.h"

namespace love
{
namespace sound
{

GameBoyChip *luax_checkgameboychip(lua_State *L, int idx)
{
	return luax_checktype<GameBoyChip>(L, idx);
}

static uint8 checkByte(lua_State *L, int idx)
{
	int value = (int) luaL_checkinteger(L, idx);
	luaL_argcheck(L, value >= 0 && value <= 255, idx, "expected a byte");
	return (uint8) value;
}

int w_GameBoyChip_write(lua_State *L)
{
	GameBoyChip *t = luax_checkgameboychip(L, 1);
	int channel = (int) luaL_checkinteger(L, 2);
	luaL_argcheck(L, channel >= 1 && channel <= GameBoyChip::CHANNEL_MAX_ENUM, 2, "expected a channel from 1 to 4");
	int index = (int) luaL_checkinteger(L, 3);
	uint8 value = checkByte(L, 4);
	luax_catchexcept(L, [&]() { t->write((GameBoyChip::Channel) (channel - 1), index, value); });
	return 0;
}

int w_GameBoyChip_writeWave(lua_State *L)
{
	GameBoyChip *t = luax_checkgameboychip(L, 1);
	int offset = (int) luaL_checkinteger(L, 2);
	uint8 value = checkByte(L, 3);
	luax_catchexcept(L, [&]() { t->writeWave(offset, value); });
	return 0;
}

int w_GameBoyChip_setPan(lua_State *L)
{
	GameBoyChip *t = luax_checkgameboychip(L, 1);
	t->setPan(checkByte(L, 2));
	return 0;
}

int w_GameBoyChip_advance(lua_State *L)
{
	GameBoyChip *t = luax_checkgameboychip(L, 1);
	SoundData *data = nullptr;
	luax_catchexcept(L, [&]() { data = t->advance(); });
	luax_pushtype(L, data);
	data->release();
	return 1;
}

int w_GameBoyChip_isQuiet(lua_State *L)
{
	luax_pushboolean(L, luax_checkgameboychip(L, 1)->isQuiet());
	return 1;
}

static const luaL_Reg w_GameBoyChip_functions[] =
{
	{ "write", w_GameBoyChip_write },
	{ "writeWave", w_GameBoyChip_writeWave },
	{ "setPan", w_GameBoyChip_setPan },
	{ "advance", w_GameBoyChip_advance },
	{ "isQuiet", w_GameBoyChip_isQuiet },
	{ 0, 0 }
};

extern "C" int luaopen_gameboychip(lua_State *L)
{
	return luax_register_type(L, &GameBoyChip::type, w_GameBoyChip_functions, nullptr);
}

} // sound
} // love
