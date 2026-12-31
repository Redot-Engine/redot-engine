/**************************************************************************/
/*  test_physics_space_step.h                                             */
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

#pragma once

#include "core/variant/typed_array.h"
#include "tests/test_macros.h"
#include "tests/test_tools.h"

#ifndef PHYSICS_2D_DISABLED
#include "servers/physics_2d/physics_server_2d.h"
#include "servers/physics_2d/physics_server_2d_dummy.h"
#endif
#ifndef PHYSICS_3D_DISABLED
#include "servers/physics_3d/physics_server_3d.h"
#include "servers/physics_3d/physics_server_3d_dummy.h"
#endif

#include "modules/modules_enabled.gen.h" // For Jolt.

#if defined(MODULE_JOLT_PHYSICS_ENABLED) && !defined(PHYSICS_3D_DISABLED)
#include "modules/jolt_physics/jolt_physics_server_3d.h"
#endif

namespace TestPhysicsSpaceStep {

class StateCounter : public Object {
	GDCLASS(StateCounter, Object);

public:
	int calls = 0;
	real_t step = 0;
	void on_state(Object *p_state) {
		calls++;
		step = p_state->call("get_step");
	}
};

#ifndef PHYSICS_2D_DISABLED
TEST_CASE("[SceneTree][PhysicsServer2D] Teleporting a kinematic body keeps its derived state current") {
	PhysicsServer2D *ps = PhysicsServer2D::get_singleton();
	if (Object::cast_to<PhysicsServer2DDummy>(ps)) {
		return; // No physics engine in this build.
	}
	const RID space = ps->space_create();
	ps->space_set_active(space, true);
	const RID shape = ps->circle_shape_create();
	ps->shape_set_data(shape, 1.0);
	const RID body = ps->body_create();
	ps->body_set_mode(body, PhysicsServer2D::BODY_MODE_KINEMATIC);
	ps->body_add_shape(body, shape);
	ps->body_set_space(body, space);
	ps->body_set_param(body, PhysicsServer2D::BODY_PARAM_CENTER_OF_MASS, Vector2(1, 0));
	ps->body_set_state(body, PhysicsServer2D::BODY_STATE_TRANSFORM, Transform2D());
	ps->space_step(space, 0.016, TypedArray<RID>());

	ps->body_teleport(body, Transform2D(Math::PI / 2, Vector2(5, 0)));
	CHECK(Transform2D(ps->body_get_state(body, PhysicsServer2D::BODY_STATE_TRANSFORM)).get_origin().is_equal_approx(Vector2(5, 0)));
	CHECK(ps->body_get_direct_state(body)->get_center_of_mass().is_equal_approx(Vector2(0, 1)));
	ps->free(body);
	ps->free(shape);
	ps->free(space);
}

TEST_CASE("[SceneTree][PhysicsServer2D] Stepping a single space") {
	PhysicsServer2D *ps = PhysicsServer2D::get_singleton();
	if (Object::cast_to<PhysicsServer2DDummy>(ps)) {
		return; // No physics engine in this build.
	}
	const RID space = ps->space_create();
	ps->space_set_active(space, true);
	const RID shape = ps->circle_shape_create();
	ps->shape_set_data(shape, 1.0);

	auto make_body = [&](const Vector2 &p_pos, const Vector2 &p_velocity) {
		const RID body = ps->body_create();
		ps->body_set_mode(body, PhysicsServer2D::BODY_MODE_RIGID);
		ps->body_add_shape(body, shape);
		ps->body_set_param(body, PhysicsServer2D::BODY_PARAM_GRAVITY_SCALE, 0.0);
		ps->body_set_param(body, PhysicsServer2D::BODY_PARAM_LINEAR_DAMP_MODE, PhysicsServer2D::BODY_DAMP_MODE_REPLACE);
		ps->body_set_param(body, PhysicsServer2D::BODY_PARAM_LINEAR_DAMP, 0.0);
		ps->body_set_space(body, space);
		ps->body_set_state(body, PhysicsServer2D::BODY_STATE_TRANSFORM, Transform2D(0, p_pos));
		ps->body_set_state(body, PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY, p_velocity);
		return body;
	};
	auto pos = [&](RID p_body) { return Transform2D(ps->body_get_state(p_body, PhysicsServer2D::BODY_STATE_TRANSFORM)).get_origin(); };

	StateCounter counter_a;
	StateCounter counter_b;
	StateCounter counter_c;

	SUBCASE("Only listed bodies move") {
		const RID a = make_body(Vector2(0, 0), Vector2(10, 0));
		const RID b = make_body(Vector2(0, 100), Vector2(0, 10));
		ps->body_set_state_sync_callback(a, callable_mp(&counter_a, &StateCounter::on_state));
		ps->body_set_state_sync_callback(b, callable_mp(&counter_b, &StateCounter::on_state));
		TypedArray<RID> only_a;
		only_a.push_back(a);

		ps->space_step(space, 0.1, only_a);
		CHECK(pos(a).is_equal_approx(Vector2(1, 0)));
		CHECK(pos(b) == Vector2(0, 100));
		CHECK(Vector2(ps->body_get_state(b, PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY)) == Vector2(0, 10));
		CHECK(counter_a.calls == 1);
		CHECK_MESSAGE(counter_b.calls == 0, "Bodies that were not simulated must not be reported.");

		ps->space_step(space, 0.1, TypedArray<RID>());
		CHECK(pos(a).is_equal_approx(Vector2(2, 0)));
		CHECK(pos(b).is_equal_approx(Vector2(0, 101)));
		CHECK(counter_b.calls == 1);
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Other bodies are obstacles that keep their state") {
		const RID a = make_body(Vector2(0, 0), Vector2(20, 0));
		const RID b = make_body(Vector2(2.5, 0), Vector2());
		ps->body_set_state(b, PhysicsServer2D::BODY_STATE_SLEEPING, true);
		ps->body_set_state_sync_callback(b, callable_mp(&counter_b, &StateCounter::on_state));
		TypedArray<RID> only_a;
		only_a.push_back(a);
		for (int i = 0; i < 30; i++) {
			ps->space_step(space, 1.0 / 60.0, only_a);
		}
		CHECK_MESSAGE(pos(a).x < 1.0, "The listed body must collide with the others.");
		CHECK(pos(b) == Vector2(2.5, 0));
		CHECK(bool(ps->body_get_state(b, PhysicsServer2D::BODY_STATE_SLEEPING)));
		CHECK(counter_b.calls == 0);
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Kinematic moves and per-step forces of other bodies are kept") {
		const RID a = make_body(Vector2(0, 0), Vector2(10, 0));
		const RID kinematic = ps->body_create();
		ps->body_set_mode(kinematic, PhysicsServer2D::BODY_MODE_KINEMATIC);
		ps->body_add_shape(kinematic, shape);
		ps->body_set_state(kinematic, PhysicsServer2D::BODY_STATE_TRANSFORM, Transform2D(0, Vector2(0, 50)));
		ps->body_set_space(kinematic, space);
		ps->body_set_state(kinematic, PhysicsServer2D::BODY_STATE_TRANSFORM, Transform2D(0, Vector2(10, 50)));
		const RID pushed = make_body(Vector2(0, -50), Vector2());
		ps->body_apply_central_force(pushed, Vector2(60, 0));
		TypedArray<RID> only_a;
		only_a.push_back(a);
		const real_t dt = 1.0 / 60.0;

		ps->space_step(space, dt, only_a);
		CHECK_MESSAGE(pos(kinematic).is_equal_approx(Vector2(0, 50)), "A pending kinematic move must wait for a real step.");
		CHECK(Vector2(ps->body_get_state(pushed, PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY)).is_zero_approx());

		ps->space_step(space, dt, TypedArray<RID>());
		CHECK(pos(kinematic).is_equal_approx(Vector2(10, 50)));
		CHECK(Vector2(ps->body_get_state(kinematic, PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY)).is_equal_approx(Vector2(600, 0)));
		CHECK_MESSAGE(Vector2(ps->body_get_state(pushed, PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY)).is_equal_approx(Vector2(1, 0)), "Forces applied for this step must survive a step the body was not part of.");
		ps->free(a);
		ps->free(kinematic);
		ps->free(pushed);
	}

	SUBCASE("Other bodies that stay asleep keep their velocity") {
		const RID a = make_body(Vector2(0, 0), Vector2(1, 0));
		const RID b = make_body(Vector2(1.9, 0), Vector2());
		ps->body_set_state(b, PhysicsServer2D::BODY_STATE_SLEEPING, true);
		TypedArray<RID> only_a;
		only_a.push_back(a);

		// Longer than the time before sleep, so the island falls asleep within the step.
		ps->space_step(space, 1.0, only_a);
		CHECK(bool(ps->body_get_state(b, PhysicsServer2D::BODY_STATE_SLEEPING)));
		CHECK(Vector2(ps->body_get_state(b, PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY)) == Vector2());
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Callbacks pending from a regular step are left for the regular flush") {
		const RID a = make_body(Vector2(0, 0), Vector2(10, 0));
		const RID b = make_body(Vector2(0, 100), Vector2(0, 10));
		ps->body_set_state_sync_callback(a, callable_mp(&counter_a, &StateCounter::on_state));
		ps->body_set_state_sync_callback(b, callable_mp(&counter_b, &StateCounter::on_state));
		const RID c = make_body(Vector2(0, -100), Vector2(0, 10));
		ps->body_set_state_sync_callback(c, callable_mp(&counter_c, &StateCounter::on_state));
		TypedArray<RID> only_a;
		only_a.push_back(a);

		ps->step(0.1);
		ps->body_set_mode(c, PhysicsServer2D::BODY_MODE_STATIC);
		ErrorDetector ed;
		ps->space_step(space, 0.05, only_a);
		CHECK_FALSE(ed.has_error);
		CHECK(counter_a.calls == 1);
		CHECK(counter_b.calls == 0);
		CHECK(counter_c.calls == 0);
		CHECK(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.05));
		ps->flush_queries();
		CHECK_MESSAGE(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.05), "The step of deferred callbacks is only reported to them.");
		CHECK(counter_b.calls == 1);
		CHECK_MESSAGE(counter_c.calls == 1, "Bodies made static after the step keep their pending callback.");
		CHECK(counter_a.step == doctest::Approx(0.05));
		CHECK_MESSAGE(counter_b.step == doctest::Approx(0.1), "Deferred callbacks report the step that queued them.");
		ps->free(a);
		ps->free(b);
		ps->free(c);
	}

	SUBCASE("Spaces stepped only with space_step report its delta") {
		const RID a = make_body(Vector2(0, 0), Vector2(10, 0));
		TypedArray<RID> only_a;
		only_a.push_back(a);
		ps->space_step(space, 0.05, only_a);
		CHECK(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.05));
		ps->space_step(space, 0.02, only_a);
		CHECK(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.02));
		ps->free(a);
	}

	ps->free(shape);
	ps->free(space);
}
#endif // PHYSICS_2D_DISABLED

#ifndef PHYSICS_3D_DISABLED
TEST_CASE("[SceneTree][PhysicsServer3D] Stepping a single space") {
	PhysicsServer3D *ps = PhysicsServer3D::get_singleton();
	if (Object::cast_to<PhysicsServer3DDummy>(ps)) {
		return; // No physics engine in this build.
	}
	const RID space = ps->space_create();
	ps->space_set_active(space, true);
	const RID shape = ps->sphere_shape_create();
	ps->shape_set_data(shape, 1.0);

	auto make_body = [&](const Vector3 &p_pos, const Vector3 &p_velocity) {
		const RID body = ps->body_create();
		ps->body_set_mode(body, PhysicsServer3D::BODY_MODE_RIGID);
		ps->body_add_shape(body, shape);
		ps->body_set_param(body, PhysicsServer3D::BODY_PARAM_GRAVITY_SCALE, 0.0);
		ps->body_set_param(body, PhysicsServer3D::BODY_PARAM_LINEAR_DAMP_MODE, PhysicsServer3D::BODY_DAMP_MODE_REPLACE);
		ps->body_set_param(body, PhysicsServer3D::BODY_PARAM_LINEAR_DAMP, 0.0);
		ps->body_set_space(body, space);
		ps->body_set_state(body, PhysicsServer3D::BODY_STATE_TRANSFORM, Transform3D(Basis(), p_pos));
		ps->body_set_state(body, PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY, p_velocity);
		return body;
	};
	auto pos = [&](RID p_body) { return Transform3D(ps->body_get_state(p_body, PhysicsServer3D::BODY_STATE_TRANSFORM)).get_origin(); };

	StateCounter counter_a;
	StateCounter counter_b;
	StateCounter counter_c;

	SUBCASE("Only listed bodies move") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(10, 0, 0));
		const RID b = make_body(Vector3(0, 100, 0), Vector3(0, 10, 0));
		ps->body_set_state_sync_callback(b, callable_mp(&counter_b, &StateCounter::on_state));
		TypedArray<RID> only_a;
		only_a.push_back(a);

		ps->space_step(space, 0.1, only_a);
		CHECK(pos(a).is_equal_approx(Vector3(1, 0, 0)));
		CHECK(pos(b).is_equal_approx(Vector3(0, 100, 0)));
		CHECK(Vector3(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY)).is_equal_approx(Vector3(0, 10, 0)));
		CHECK(counter_b.calls == 0);

		ps->space_step(space, 0.1, TypedArray<RID>());
		CHECK(pos(a).is_equal_approx(Vector3(2, 0, 0)));
		CHECK(pos(b).is_equal_approx(Vector3(0, 101, 0)));
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Other bodies are obstacles that keep their state") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(20, 0, 0));
		const RID b = make_body(Vector3(2.5, 0, 0), Vector3());
		ps->body_set_state(b, PhysicsServer3D::BODY_STATE_SLEEPING, true);
		TypedArray<RID> only_a;
		only_a.push_back(a);
		for (int i = 0; i < 30; i++) {
			ps->space_step(space, 1.0 / 60.0, only_a);
		}
		CHECK(pos(a).x < 1.0);
		CHECK(pos(b).is_equal_approx(Vector3(2.5, 0, 0)));
		CHECK(bool(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_SLEEPING)));
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Kinematic moves and per-step forces of other bodies are kept") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(10, 0, 0));
		const RID kinematic = ps->body_create();
		ps->body_set_mode(kinematic, PhysicsServer3D::BODY_MODE_KINEMATIC);
		ps->body_add_shape(kinematic, shape);
		ps->body_set_state(kinematic, PhysicsServer3D::BODY_STATE_TRANSFORM, Transform3D(Basis(), Vector3(0, 50, 0)));
		ps->body_set_space(kinematic, space);
		ps->body_set_state(kinematic, PhysicsServer3D::BODY_STATE_TRANSFORM, Transform3D(Basis(), Vector3(10, 50, 0)));
		const RID pushed = make_body(Vector3(0, -50, 0), Vector3());
		ps->body_apply_central_force(pushed, Vector3(60, 0, 0));
		TypedArray<RID> only_a;
		only_a.push_back(a);
		const real_t dt = 1.0 / 60.0;

		ps->space_step(space, dt, only_a);
		CHECK_MESSAGE(pos(kinematic).is_equal_approx(Vector3(0, 50, 0)), "A pending kinematic move must wait for a real step.");
		CHECK(Vector3(ps->body_get_state(pushed, PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY)).is_zero_approx());

		ps->space_step(space, dt, TypedArray<RID>());
		CHECK(pos(kinematic).is_equal_approx(Vector3(10, 50, 0)));
		CHECK(Vector3(ps->body_get_state(kinematic, PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY)).is_equal_approx(Vector3(600, 0, 0)));
		CHECK_MESSAGE(Vector3(ps->body_get_state(pushed, PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY)).is_equal_approx(Vector3(1, 0, 0)), "Forces applied for this step must survive a step the body was not part of.");
		ps->free(a);
		ps->free(kinematic);
		ps->free(pushed);
	}

	SUBCASE("Other bodies that stay asleep keep their velocity") {
		// Slower than every engine's sleep threshold, so the whole island can fall asleep within the step.
		const RID a = make_body(Vector3(0, 0, 0), Vector3(0.02, 0, 0));
		const RID b = make_body(Vector3(1.9, 0, 0), Vector3());
		ps->body_set_state(b, PhysicsServer3D::BODY_STATE_SLEEPING, true);
		TypedArray<RID> only_a;
		only_a.push_back(a);

		// Longer than the time before sleep, so the island falls asleep within the step.
		ps->space_step(space, 1.0, only_a);
		CHECK(bool(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_SLEEPING)));
		CHECK(Vector3(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY)) == Vector3());
		CHECK_MESSAGE(pos(b) == Vector3(1.9, 0, 0), "Engines that zero the velocity of sleeping bodies must still restore the position.");
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Other sleeping bodies with a pending force stay asleep") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(10, 0, 0));
		const RID b = make_body(Vector3(0, 100, 0), Vector3());
		ps->body_apply_central_force(b, Vector3(1, 0, 0));
		ps->body_set_state(b, PhysicsServer3D::BODY_STATE_SLEEPING, true);
		REQUIRE(bool(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_SLEEPING)));
		TypedArray<RID> only_a;
		only_a.push_back(a);
		ps->space_step(space, 1.0 / 60.0, only_a);
		CHECK(bool(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_SLEEPING)));
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Other resting bodies still fall asleep") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(1, 0, 0));
		const RID b = make_body(Vector3(0, 100, 0), Vector3());
		TypedArray<RID> only_a;
		only_a.push_back(a);
		for (int i = 0; i < 100 && !bool(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_SLEEPING)); i++) {
			ps->space_step(space, 0.05, TypedArray<RID>());
			ps->space_step(space, 0.05, only_a);
		}
		CHECK(bool(ps->body_get_state(b, PhysicsServer3D::BODY_STATE_SLEEPING)));
		ps->free(a);
		ps->free(b);
	}

	SUBCASE("Other kinematic bodies put to sleep with a pending move stay asleep") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(10, 0, 0));
		const RID kinematic = ps->body_create();
		ps->body_set_mode(kinematic, PhysicsServer3D::BODY_MODE_KINEMATIC);
		ps->body_add_shape(kinematic, shape);
		ps->body_set_space(kinematic, space);
		ps->body_set_state(kinematic, PhysicsServer3D::BODY_STATE_TRANSFORM, Transform3D(Basis(), Vector3(10, 50, 0)));
		// Engines that never let kinematic bodies sleep keep them awake.
		ps->body_set_state(kinematic, PhysicsServer3D::BODY_STATE_SLEEPING, true);
		const bool sleeping = ps->body_get_state(kinematic, PhysicsServer3D::BODY_STATE_SLEEPING);
		TypedArray<RID> only_a;
		only_a.push_back(a);

		ps->space_step(space, 1.0 / 60.0, only_a);
		CHECK(bool(ps->body_get_state(kinematic, PhysicsServer3D::BODY_STATE_SLEEPING)) == sleeping);
		ps->free(a);
		ps->free(kinematic);
	}

	SUBCASE("Callbacks pending from a regular step are left for the regular flush") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(10, 0, 0));
		const RID b = make_body(Vector3(0, 100, 0), Vector3(0, 10, 0));
		ps->body_set_state_sync_callback(a, callable_mp(&counter_a, &StateCounter::on_state));
		ps->body_set_state_sync_callback(b, callable_mp(&counter_b, &StateCounter::on_state));
		const RID c = make_body(Vector3(0, -100, 0), Vector3(0, 10, 0));
		ps->body_set_state_sync_callback(c, callable_mp(&counter_c, &StateCounter::on_state));
		TypedArray<RID> only_a;
		only_a.push_back(a);

		ps->step(0.1);
		ps->body_set_mode(c, PhysicsServer3D::BODY_MODE_STATIC);
		ErrorDetector ed;
		ps->space_step(space, 0.05, only_a);
		CHECK_FALSE(ed.has_error);
		CHECK(counter_a.calls == 1);
		CHECK(counter_b.calls == 0);
		CHECK(counter_c.calls == 0);
		CHECK(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.05));
		ps->flush_queries();
		CHECK_MESSAGE(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.05), "The step of deferred callbacks is only reported to them.");
		CHECK(counter_b.calls == 1);
		CHECK_MESSAGE(counter_c.calls == 1, "Bodies made static after the step keep their pending callback.");
		CHECK(counter_a.step == doctest::Approx(0.05));
		CHECK_MESSAGE(counter_b.step == doctest::Approx(0.1), "Deferred callbacks report the step that queued them.");
		ps->free(a);
		ps->free(b);
		ps->free(c);
	}

	SUBCASE("Spaces stepped only with space_step report its delta") {
		const RID a = make_body(Vector3(0, 0, 0), Vector3(10, 0, 0));
		TypedArray<RID> only_a;
		only_a.push_back(a);
		ps->space_step(space, 0.05, only_a);
		CHECK(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.05));
		ps->space_step(space, 0.02, only_a);
		CHECK(ps->body_get_direct_state(a)->get_step() == doctest::Approx(0.02));
		ps->free(a);
	}

#ifdef MODULE_JOLT_PHYSICS_ENABLED
	JoltPhysicsServer3D *jolt = JoltPhysicsServer3D::get_singleton();
	if (jolt) {
		SUBCASE("Jolt joint forces use the latest step while regular callbacks are pending") {
			const RID a = make_body(Vector3(0, 0, 0), Vector3());
			ps->body_set_param(a, PhysicsServer3D::BODY_PARAM_GRAVITY_SCALE, 1.0);
			const RID b = make_body(Vector3(0, 100, 0), Vector3(0, 10, 0));
			ps->body_set_state_sync_callback(b, callable_mp(&counter_b, &StateCounter::on_state));
			const RID joint = ps->joint_create();
			ps->joint_make_pin(joint, a, Vector3(), RID(), Vector3());
			TypedArray<RID> only_a;
			only_a.push_back(a);

			ps->step(0.1);
			const float weight = jolt->pin_joint_get_applied_force(joint);
			CHECK(weight > 1.0);
			ps->space_step(space, 0.05, only_a);
			CHECK(jolt->pin_joint_get_applied_force(joint) == doctest::Approx(weight).epsilon(0.05));
			ps->flush_queries();
			CHECK(counter_b.step == doctest::Approx(0.1));
			ps->free(joint);
			ps->free(a);
			ps->free(b);
		}
	}
#endif // MODULE_JOLT_PHYSICS_ENABLED

	ps->free(shape);
	ps->free(space);
}
#endif // PHYSICS_3D_DISABLED

} // namespace TestPhysicsSpaceStep
