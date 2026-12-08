// Copyright 2026, RiftWalker contributors
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  XR_HTCX_vive_tracker_interaction API functions.
 * @ingroup oxr_api
 */

#include "xrt/xrt_compiler.h"
#include "xrt/xrt_system.h"

#include "util/u_trace_marker.h"

#include "oxr_objects.h"
#include "oxr_logger.h"
#include "oxr_two_call.h"
#include "oxr_vive_tracker.h"

#include "oxr_api_funcs.h"
#include "oxr_api_verify.h"


#ifdef OXR_HAVE_HTCX_vive_tracker_interaction

/*!
 * The trackers as the system's devices are now, read through a short lived
 * io cache: the same view of the devices and roles that a session's
 * bindings use. No trackers before the application has asked for the system.
 */
static XrResult
current_tracker_paths(struct oxr_logger *log,
                      struct oxr_instance *inst,
                      XrViveTrackerPathsHTCX *out_paths,
                      uint32_t *out_count)
{
	struct oxr_system *sys = &inst->system;
	*out_count = 0;

	os_mutex_lock(&inst->system_init_lock);
	struct xrt_system_devices *xsysd = sys->xsysd;
	struct xrt_space_overseer *xso = sys->xso;
	os_mutex_unlock(&inst->system_init_lock);

	if (xsysd == NULL || xso == NULL) {
		return XR_SUCCESS;
	}

	struct xrt_io_cache *xic = NULL;
	xrt_result_t xret = xrt_system_devices_create_io_cache(xsysd, xso, &xic);
	if (xret != XRT_SUCCESS || xic == NULL) {
		return oxr_error(log, XR_ERROR_RUNTIME_FAILURE, "Failed to create an io cache");
	}

	struct xrt_io_cache_info info;
	xret = xrt_io_cache_get_info(xic, &info);
	xrt_io_cache_destroy(&xic);
	if (xret != XRT_SUCCESS) {
		return oxr_error(log, XR_ERROR_RUNTIME_FAILURE, "Failed to read the io cache");
	}

	return oxr_vive_tracker_paths_from_info(log, inst, &info, out_paths, out_count);
}

XRAPI_ATTR XrResult XRAPI_CALL
oxr_xrEnumerateViveTrackerPathsHTCX(XrInstance instance,
                                    uint32_t pathCapacityInput,
                                    uint32_t *pathCountOutput,
                                    XrViveTrackerPathsHTCX *paths)
{
	OXR_TRACE_MARKER();

	struct oxr_instance *inst;
	struct oxr_logger log;
	OXR_VERIFY_INSTANCE_AND_INIT_LOG(&log, instance, inst, "xrEnumerateViveTrackerPathsHTCX");
	OXR_VERIFY_EXTENSION(&log, inst, HTCX_vive_tracker_interaction);
	OXR_VERIFY_ARG_NOT_NULL(&log, pathCountOutput);
	if (pathCapacityInput > 0) {
		OXR_VERIFY_ARG_NOT_NULL(&log, paths);
		for (uint32_t i = 0; i < pathCapacityInput; i++) {
			OXR_VERIFY_ARG_ARRAY_ELEMENT_TYPE(&log, paths, i, XR_TYPE_VIVE_TRACKER_PATHS_HTCX);
		}
	}

	XrViveTrackerPathsHTCX now[XRT_SYSTEM_MAX_DEVICES];
	uint32_t count = 0;
	XrResult ret = current_tracker_paths(&log, inst, now, &count);
	if (ret != XR_SUCCESS) {
		return ret;
	}

	OXR_TWO_CALL_CHECK_ONLY(&log, pathCapacityInput, pathCountOutput, count, XR_SUCCESS);

	// Keep the application's type and next.
	for (uint32_t i = 0; i < count; i++) {
		paths[i].persistentPath = now[i].persistentPath;
		paths[i].rolePath = now[i].rolePath;
	}

	return XR_SUCCESS;
}

#endif // OXR_HAVE_HTCX_vive_tracker_interaction
