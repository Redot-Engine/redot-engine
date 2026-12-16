/**************************************************************************/
/*  unity_animation.h                                                     */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#ifndef UNITY_ANIMATION_H
#define UNITY_ANIMATION_H

#include "core/io/resource.h"
#include "core/templates/hash_map.h"
#include "core/variant/array.h"
#include "scene/animation/animation_node_state_machine.h"
#include "scene/resources/animation.h"

/// Converts Unity animation clips into Godot `Animation` resources.
///
/// Unity stores clips as TRS curves keyed by a hierarchy path relative to the
/// Animator. Godot's `Animation` tracks use the same idea, so the conversion is
/// a matter of re-keying the curves (and mirroring the X axis to match the
/// scene conversion).
class UnityAnimationConverter {
public:
	struct Result {
		String name;
		Ref<Animation> animation;
		double length = 0.0;
		int track_count = 0;
		Vector<String> warnings;
	};

	/// Reads a `.anim` file and returns the equivalent Godot animation.
	static Result convert_clip(const String &p_path);

	struct ControllerResult {
		String name;
		Ref<AnimationNodeStateMachine> state_machine;
		/// Animation name (stable, derived from the clip GUID) -> clip GUID.
		HashMap<String, String> clips;
		Vector<String> warnings;
		int state_count = 0;
	};

	/// Reads an AnimatorController `.controller` file and returns a state machine
	/// whose states reference animation names produced by animation_name_for_clip().
	static ControllerResult convert_controller(const String &p_path);

	/// The name a converted clip is registered under in an AnimationPlayer.
	static String animation_name_for_clip(const String &p_clip_guid);
};

#endif // UNITY_ANIMATION_H
