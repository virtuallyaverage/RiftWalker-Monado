// Copyright 2026, RiftWalker contributors
// SPDX-License-Identifier: BSL-1.0
/*!
 * @file
 * @brief  XR_HTCX_vive_tracker_interaction: tracker paths and the tracker
 *         connected event.
 * @ingroup oxr_main
 */

#include "util/u_misc.h"

#include "oxr_objects.h"
#include "oxr_logger.h"
#include "oxr_vive_tracker.h"

#include "actions/oxr_subaction.h"
#include "actions/oxr_io_cache.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


bool
oxr_vive_tracker_enabled(const struct oxr_instance *inst)
{
#ifdef OXR_HAVE_HTCX_vive_tracker_interaction
	return inst->extensions.HTCX_vive_tracker_interaction;
#else
	(void)inst;
	return false;
#endif
}

#ifdef OXR_HAVE_HTCX_vive_tracker_interaction

/*
 *
 * Helpers.
 *
 */

struct oxr_vive_tracker_paths_node
{
	XrViveTrackerPathsHTCX paths;
	struct oxr_vive_tracker_paths_node *next;
};

static XrPath
role_path(const struct oxr_instance *inst, enum xrt_tracker_role role)
{
	switch (role) {
#define ROLE_CASE(NAME, ROLE)                                                                                          \
	case ROLE: return inst->path_cache.NAME;
		OXR_FOR_EACH_VIVE_TRACKER_ROLE(ROLE_CASE)
#undef ROLE_CASE
	default: return XR_NULL_PATH;
	}
}

static bool
is_tracker(const struct xrt_io_cache_device *dev)
{
	return dev->tracker_role != XRT_TRACKER_ROLE_NONE || dev->name == XRT_DEVICE_VIVE_TRACKER ||
	       dev->type == XRT_DEVICE_TYPE_GENERIC_TRACKER;
}

/*!
 * The persistent path of a device: its serial as one valid path component
 * (lower case letters, digits, '-', '_' and '.'; anything else becomes '_'),
 * or its device id when it has no serial.
 */
static XrResult
persistent_path(struct oxr_logger *log,
                struct oxr_instance *inst,
                const struct xrt_io_cache_device *dev,
                XrPath *out_path)
{
	static const char prefix[] = "/user/vive_tracker_htcx/serial/";
	char str[sizeof(prefix) + XRT_DEVICE_NAME_LEN + 32];
	size_t len = snprintf(str, sizeof(str), "%s", prefix);

	bool only_dots = true;
	for (size_t i = 0; i < sizeof(dev->serial) && dev->serial[i] != '\0' && len + 1 < sizeof(str); i++) {
		char c = dev->serial[i];
		if (c >= 'A' && c <= 'Z') {
			c = (char)(c - 'A' + 'a');
		}
		bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
		c = ok ? c : '_';
		only_dots = only_dots && c == '.';
		str[len++] = c;
	}
	str[len] = '\0';

	// No serial, or one that would be "." or "..": use the device id.
	if (len == sizeof(prefix) - 1 || only_dots) {
		len = snprintf(str, sizeof(str), "%sdevice_%" PRIu64, prefix, dev->id.val);
	}

	return oxr_path_get_or_create(log, inst, str, len, out_path);
}

static const XrViveTrackerPathsHTCX *
stored_paths_locked(struct oxr_vive_tracker_state *state, const XrViveTrackerPathsHTCX *paths)
{
	for (struct oxr_vive_tracker_paths_node *node = state->event_paths; node != NULL; node = node->next) {
		if (node->paths.persistentPath == paths->persistentPath && node->paths.rolePath == paths->rolePath) {
			return &node->paths;
		}
	}

	struct oxr_vive_tracker_paths_node *node = U_TYPED_CALLOC(struct oxr_vive_tracker_paths_node);
	if (node == NULL) {
		return NULL;
	}

	node->paths = *paths;
	node->paths.next = NULL;
	node->next = state->event_paths;
	state->event_paths = node;

	return &node->paths;
}


/*
 *
 * 'Exported' functions.
 *
 */

XrResult
oxr_vive_tracker_state_init(struct oxr_vive_tracker_state *state)
{
	U_ZERO(state);

	if (os_mutex_init(&state->mutex) < 0) {
		return XR_ERROR_RUNTIME_FAILURE;
	}

	return XR_SUCCESS;
}

void
oxr_vive_tracker_state_fini(struct oxr_vive_tracker_state *state)
{
	struct oxr_vive_tracker_paths_node *node = state->event_paths;
	while (node != NULL) {
		struct oxr_vive_tracker_paths_node *next = node->next;
		free(node);
		node = next;
	}
	state->event_paths = NULL;

	os_mutex_destroy(&state->mutex);
}

XrResult
oxr_vive_tracker_paths_from_info(struct oxr_logger *log,
                                 struct oxr_instance *inst,
                                 const struct xrt_io_cache_info *info,
                                 XrViveTrackerPathsHTCX *out_paths,
                                 uint32_t *out_count)
{
	uint32_t count = 0;

	for (uint32_t i = 0; i < info->device_count && count < XRT_SYSTEM_MAX_DEVICES; i++) {
		const struct xrt_io_cache_device *dev = &info->devices[i];
		if (!is_tracker(dev)) {
			continue;
		}

		XrViveTrackerPathsHTCX *paths = &out_paths[count];
		*paths = (XrViveTrackerPathsHTCX){.type = XR_TYPE_VIVE_TRACKER_PATHS_HTCX};

		XrResult ret = persistent_path(log, inst, dev, &paths->persistentPath);
		if (ret != XR_SUCCESS) {
			return ret;
		}

		/*
		 * One device per role path: the first device with the role has
		 * it, as the role path's bindings do (oxr_io_cache_role_index).
		 */
		if (oxr_io_cache_tracker_role_index(info, dev->tracker_role) == (int32_t)i) {
			paths->rolePath = role_path(inst, dev->tracker_role);
		}

		count++;
	}

	*out_count = count;

	return XR_SUCCESS;
}

XrResult
oxr_vive_tracker_notice_devices(struct oxr_logger *log, struct oxr_instance *inst, const struct xrt_io_cache_info *info)
{
	if (!inst->extensions.HTCX_vive_tracker_interaction) {
		return XR_SUCCESS;
	}

	struct oxr_vive_tracker_state *state = &inst->vive_tracker;

	XrViveTrackerPathsHTCX now[XRT_SYSTEM_MAX_DEVICES];
	uint32_t now_count = 0;
	XrResult ret = oxr_vive_tracker_paths_from_info(log, inst, info, now, &now_count);
	if (ret != XR_SUCCESS) {
		return ret;
	}

	os_mutex_lock(&state->mutex);

	for (uint32_t i = 0; i < now_count && ret == XR_SUCCESS; i++) {
		bool told = false;
		for (uint32_t k = 0; k < state->known_count; k++) {
			if (state->known[k].persistentPath == now[i].persistentPath &&
			    state->known[k].rolePath == now[i].rolePath) {
				told = true;
				break;
			}
		}
		if (told) {
			continue;
		}

		// A tracker that is new, or whose role changed.
		const XrViveTrackerPathsHTCX *stored = stored_paths_locked(state, &now[i]);
		if (stored == NULL) {
			ret = oxr_error(log, XR_ERROR_RUNTIME_FAILURE, "Out of memory");
			break;
		}
		ret = oxr_event_push_XrEventDataViveTrackerConnectedHTCX(log, inst, stored);
	}

	if (ret == XR_SUCCESS) {
		memcpy(state->known, now, sizeof(now[0]) * now_count);
		state->known_count = now_count;
	}

	os_mutex_unlock(&state->mutex);

	return ret;
}

#endif // OXR_HAVE_HTCX_vive_tracker_interaction
