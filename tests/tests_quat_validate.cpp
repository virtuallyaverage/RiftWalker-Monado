// Copyright 2026, RiftWalker contributors
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief Test the quaternion validation and normalization checks.
 * @author RiftWalker contributors
 */

#include "catch_amalgamated.hpp"

#include "math/m_api.h"

#include <limits>

static constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
static constexpr float kInf = std::numeric_limits<float>::infinity();
static constexpr float kEpsilon = std::numeric_limits<float>::epsilon();

TEST_CASE("math_quat_ensure_normalized")
{
	SECTION("Accepts the identity unchanged")
	{
		struct xrt_quat q = XRT_QUAT_IDENTITY;
		CHECK(math_quat_ensure_normalized(&q));
		CHECK(q.x == 0.0f);
		CHECK(q.y == 0.0f);
		CHECK(q.z == 0.0f);
		CHECK(q.w == 1.0f);
	}

	SECTION("Normalizes a quaternion within the float tolerance")
	{
		struct xrt_quat q = {0.0f, 0.0f, 0.0f, 1.0f + 3.0f * kEpsilon};
		CHECK(math_quat_ensure_normalized(&q));
		CHECK(math_quat_validate(&q));
	}

	SECTION("Rejects a quaternion that is not near unit length")
	{
		struct xrt_quat zero = {0.0f, 0.0f, 0.0f, 0.0f};
		CHECK_FALSE(math_quat_ensure_normalized(&zero));

		struct xrt_quat half = {0.0f, 0.0f, 0.0f, 0.5f};
		CHECK_FALSE(math_quat_ensure_normalized(&half));

		struct xrt_quat large = {1.0f, 1.0f, 1.0f, 1.0f};
		CHECK_FALSE(math_quat_ensure_normalized(&large));
	}

	SECTION("Rejects NaN in any coefficient")
	{
		for (int i = 0; i < 4; i++) {
			struct xrt_quat q = XRT_QUAT_IDENTITY;
			float *c[4] = {&q.x, &q.y, &q.z, &q.w};
			*c[i] = kNaN;
			CAPTURE(i);
			CHECK_FALSE(math_quat_ensure_normalized(&q));
		}

		struct xrt_quat all = {kNaN, kNaN, kNaN, kNaN};
		CHECK_FALSE(math_quat_ensure_normalized(&all));
	}

	SECTION("Rejects infinity in any coefficient")
	{
		for (int i = 0; i < 4; i++) {
			struct xrt_quat q = XRT_QUAT_IDENTITY;
			float *c[4] = {&q.x, &q.y, &q.z, &q.w};
			*c[i] = (i % 2 == 0) ? kInf : -kInf;
			CAPTURE(i);
			CHECK_FALSE(math_quat_ensure_normalized(&q));
		}
	}
}

TEST_CASE("math_quat_validate rejects non-finite quaternions")
{
	struct xrt_quat nan_q = {0.0f, 0.0f, 0.0f, kNaN};
	CHECK_FALSE(math_quat_validate(&nan_q));
	CHECK_FALSE(math_quat_validate_within_1_percent(&nan_q));

	struct xrt_quat inf_q = {0.0f, 0.0f, 0.0f, kInf};
	CHECK_FALSE(math_quat_validate(&inf_q));
	CHECK_FALSE(math_quat_validate_within_1_percent(&inf_q));

	struct xrt_quat identity = XRT_QUAT_IDENTITY;
	CHECK(math_quat_validate(&identity));
	CHECK(math_quat_validate_within_1_percent(&identity));
}
