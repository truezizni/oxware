/*
*	OXWARE developed by oxiKKK
*	Copyright (c) 2023
*
*	This program is licensed under the MIT license. By downloading, copying,
*	installing or using this software you agree to this license.
*
*	License Agreement
*
*	Permission is hereby granted, free of charge, to any person obtaining a
*	copy of this software and associated documentation files (the "Software"),
*	to deal in the Software without restriction, including without limitation
*	the rights to use, copy, modify, merge, publish, distribute, sublicense,
*	and/or sell copies of the Software, and to permit persons to whom the
*	Software is furnished to do so, subject to the following conditions:
*
*	The above copyright notice and this permission notice shall be included
*	in all copies or substantial portions of the Software.
*
*	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
*	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
*	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
*	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
*	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
*	FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
*	IN THE SOFTWARE.
*/

#include "precompiled.h"

VarBoolean aimbot_enable("aimbot_enable", "Enables aimbot", false);
VarInteger aimbot_fov("aimbot_fov", "Field of view (degrees) in which enemies are picked", 10, 1, 180);
VarFloat aimbot_smoothing("aimbot_smoothing", "How fast the view moves to the target. 1 = instant", 6.0f, 1.0f, 25.0f);
VarInteger aimbot_aim_point("aimbot_aim_point", "Point of the enemy body to aim at", 0, 0, 2);
VarInteger aimbot_key("aimbot_key", "Aimbot aim key", 3, 0, 9);
VarBoolean aimbot_only_visible("aimbot_only_visible", "Only aims at enemies not blocked by the world", true);
VarBoolean aimbot_ignore_team("aimbot_ignore_team", "Doesn't aim at teammates", true);
VarBoolean aimbot_recoil_comp("aimbot_recoil_comp", "Compensates weapon recoil (punch angle) so shots land on the target while spraying", true);

// all of the aim keys. the index inside of this array is what 'aimbot_key' holds.
static const std::pair<int, const char*> s_aim_keys[] =
{
	{ VK_LBUTTON,	"Mouse1" },
	{ VK_RBUTTON,	"Mouse2" },
	{ VK_MBUTTON,	"Mouse3" },
	{ VK_XBUTTON1,	"Mouse4" },
	{ VK_XBUTTON2,	"Mouse5" },
	{ VK_SHIFT,		"Shift" },
	{ VK_CONTROL,	"Ctrl" },
	{ VK_MENU,		"Alt" },
	{ VK_CAPITAL,	"Caps lock" },
	{ 'F',			"F" },
};

bool CAimbot::is_aim_key_down()
{
	int index = aimbot_key.get_value();
	if (index < 0 || index >= OX_ARRAYSIZE(s_aim_keys))
	{
		return false;
	}

	bool valid_key = false;
	auto& key = g_user_input_i->get_key(s_aim_keys[index].first, &valid_key);

	return valid_key && key.is_down();
}

float CAimbot::get_aim_point_offset(const CGenericPlayer& player)
{
	switch (aimbot_aim_point.get_value())
	{
		case 0: return player.get_bounding_box_max().z - 6.0f;	// head
		case 1: return player.get_bounding_box_max().z * 0.65f;	// neck
		case 2: return player.get_bounding_box_max().z * 0.35f;	// chest
	}

	return player.get_bounding_box_max().z - 6.0f;
}

bool CAimbot::is_point_visible(const Vector& eye, const Vector& point, int target_ent_index)
{
	// the engine trace function takes a mutable float pointer, so pass copies.
	Vector start = eye;
	Vector end = point;

	hl::pmtrace_t* tr = CMemoryHookMgr::the().cl_enginefuncs()->pfnPM_TraceLine(
		start, end, PM_TRACELINE_ANYVISIBLE, CLocalState::the().get_current_hull_tracing(), -1);

	if (!tr)
	{
		// can't trace, just allow the target.
		return true;
	}

	// trace didn't hit anything -> the point is visible.
	// trace ended inside of the target player -> visible too.
	return tr->fraction >= 1.0f || tr->ent == target_ent_index;
}

void CAimbot::update_clientmove(float frametime, hl::usercmd_t* cmd)
{
	if (!aimbot_enable.get_value() || CPanic::the().panicking())
	{
		return;
	}

	// don't aim while the cheat ui is up.
	if (COxWareUI::the().should_disable_ingame_input())
	{
		return;
	}

	if (!is_aim_key_down())
	{
		return;
	}

	auto local = CLocalState::the().local_player();
	if (!local || !local->is_valid() || !local->is_alive())
	{
		return;
	}

	auto clientdata = CLocalState::the().get_current_frame_clientdata();
	if (!clientdata)
	{
		return;
	}

	// eye position = local origin + the exact view offset the server gives us.
	Vector eye = clientdata->origin + clientdata->view_ofs;

	Vector current_angles = cmd->viewangles;

	Vector forward;
	CMath::the().angle_vectors(current_angles, &forward, NULL, NULL);

	// only accept targets inside of the fov cone. 'best_dot' starts off as the
	// fov cone threshold and gets raised as better fitting targets are found.
	float best_dot = cosf(CMath::the().deg2rad((float)aimbot_fov.get_value()));

	int best_index = -1;
	Vector best_point;

	for (auto& [index, player] : CEntityMgr::the().m_known_players)
	{
		if (!player.is_valid() || !player.is_alive() || player.is_local_player() || player.is_local_spectating())
		{
			continue;
		}

		if (aimbot_ignore_team.get_value() && CGameUtil::the().is_player_on_enemy_team(player.cl_entity()->index) != 1)
		{
			continue;
		}

		auto ent = player.cl_entity();
		if (!ent || ent->origin.IsZero())
		{
			continue;
		}

		Vector point = ent->origin + Vector(0, 0, get_aim_point_offset(player));

		if (aimbot_only_visible.get_value() && !is_point_visible(eye, point, ent->index))
		{
			continue;
		}

		Vector dir = point - eye;
		float len = dir.Length();
		if (len < 1.0f)
		{
			continue;
		}

		dir /= len;

		float dot = forward.Dot(dir);
		if (dot > best_dot)
		{
			best_dot = dot;
			best_index = index;
			best_point = point;
		}
	}

	if (best_index == -1)
	{
		return;
	}

	Vector target_angles;
	CMath::the().vector_angles((best_point - eye).Normalize(), target_angles);

	// smoothly move the view to the target. interp_angles handles the shortest
	// path around the 360 degree boundary for us.
	float frac = 1.0f / aimbot_smoothing.get_value();
	Vector new_angles;
	CMath::the().interp_angles(current_angles, target_angles, new_angles, frac);

	if (aimbot_recoil_comp.get_value())
	{
		// in goldsrc, the actual shot goes out at view+punch*2 (the punch angle
		// kicks the shot up), so subtract it from the final view angles to make
		// the shot land exactly on the target while spraying.
		new_angles = new_angles - Vector(clientdata->punchangle.x * 2.0f, clientdata->punchangle.y * 2.0f, 0.0f);
	}

	cmd->viewangles = new_angles;
}
