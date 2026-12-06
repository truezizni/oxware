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

#ifndef AIMBOT_H
#define AIMBOT_H
#pragma once

extern VarBoolean aimbot_enable;
extern VarInteger aimbot_fov;
extern VarFloat aimbot_smoothing;
extern VarInteger aimbot_aim_point;
extern VarInteger aimbot_key;
extern VarBoolean aimbot_only_visible;
extern VarBoolean aimbot_ignore_team;
extern VarBoolean aimbot_recoil_comp;

class CAimbot
{
public:
	DECL_BASIC_CLASS(CAimbot);

public:
	// called from the CL_CreateMove detour. when the aim key is held, picks the
	// best fitting enemy target within the configured fov cone and smoothly
	// moves the view to it by modifying the usercmd viewangles.
	void update_clientmove(float frametime, hl::usercmd_t* cmd);

private:
	bool is_aim_key_down();
	float get_aim_point_offset(const CGenericPlayer& player);
	bool is_point_visible(const Vector& eye, const Vector& point, int target_ent_index);
};

#endif // AIMBOT_H
