// Copyright 2026, RiftWalker contributors
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  XR_HTCX_vive_tracker_interaction: tracker paths and the tracker
 *         connected event.
 *
 * A tracker is a device in the io cache that has a tracker role, or that is
 * named @ref XRT_DEVICE_VIVE_TRACKER. Its role path is
 * /user/vive_tracker_htcx/role/<role> (XR_NULL_PATH without a role) and its
 * persistent path is made from its serial:
 * /user/vive_tracker_htcx/serial/<serial>, lower case, with every character
 * that an OpenXR path may not hold replaced by '_'.
 *
 * @ingroup oxr_main
 */

#pragma once

#include "xrt/xrt_io_cache.h"
#include "xrt/xrt_limits.h"

#include "os/os_threading.h"

#include "oxr_extension_support.h"
#include "oxr_forward_declarations.h"


#ifdef __cplusplus
extern "C" {
#endif

#ifdef OXR_HAVE_HTCX_vive_tracker_interaction

struct oxr_vive_tracker_paths_node;

/*!
 * Per instance state of XR_HTCX_vive_tracker_interaction.
 *
 * @ingroup oxr_main
 */
struct oxr_vive_tracker_state
{
	//! Protects every field below.
	struct os_mutex mutex;

	//! The trackers and roles last told to the application.
	XrViveTrackerPathsHTCX known[XRT_SYSTEM_MAX_DEVICES];

	//! Number of valid entries in @ref known.
	uint32_t known_count;

	/*!
	 * Storage that the paths pointer of each
	 * XrEventDataViveTrackerConnectedHTCX points into. Entries never move
	 * and live as long as the instance; one per distinct pair of paths.
	 */
	struct oxr_vive_tracker_paths_node *event_paths;
};

/*!
 * @public @memberof oxr_vive_tracker_state
 */
XRT_CHECK_RESULT XrResult
oxr_vive_tracker_state_init(struct oxr_vive_tracker_state *state);

/*!
 * @public @memberof oxr_vive_tracker_state
 */
void
oxr_vive_tracker_state_fini(struct oxr_vive_tracker_state *state);

/*!
 * The paths of every tracker in @p info, in device order.
 *
 * @param      log       Logger.
 * @param      inst      Instance, its path store makes the paths.
 * @param      info      Device layout of an io cache.
 * @param[out] out_paths Room for @ref XRT_SYSTEM_MAX_DEVICES entries.
 * @param[out] out_count Number of trackers written.
 */
XRT_CHECK_RESULT XrResult
oxr_vive_tracker_paths_from_info(struct oxr_logger *log,
                                 struct oxr_instance *inst,
                                 const struct xrt_io_cache_info *info,
                                 XrViveTrackerPathsHTCX *out_paths,
                                 uint32_t *out_count);

/*!
 * Compare the trackers in @p info with the ones last told to the
 * application and queue XrEventDataViveTrackerConnectedHTCX for each tracker
 * that is new or whose role changed. Does nothing unless the instance
 * enabled the extension.
 *
 * Called whenever a session (re)binds its actions to the devices.
 */
XRT_CHECK_RESULT XrResult
oxr_vive_tracker_notice_devices(struct oxr_logger *log,
                                struct oxr_instance *inst,
                                const struct xrt_io_cache_info *info);

#endif // OXR_HAVE_HTCX_vive_tracker_interaction

/*!
 * Has the application enabled XR_HTCX_vive_tracker_interaction? Only then
 * are the tracker role paths valid subaction and top-level user paths.
 */
bool
oxr_vive_tracker_enabled(const struct oxr_instance *inst);


#ifdef __cplusplus
}
#endif
