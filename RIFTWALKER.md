# RiftWalker-Monado

<!--
Copyright 2026, RiftWalker contributors

SPDX-License-Identifier: BSL-1.0
-->

This repository is [Monado](https://gitlab.freedesktop.org/monado/monado)
with a small series of patches for
[RiftWalker](https://github.com/virtuallyaverage/RiftWalker). RiftWalker
builds Monado's OpenXR parts from this repository (its `external/monado`
submodule) and runs them in its own service, `rw-monado`.

The upstream project is Monado. For Monado itself, use the upstream
repository. Report problems with these patches to RiftWalker, not to Monado.

## Branches and tags

| Name | What it is |
| --- | --- |
| `rw/<sha>` | Upstream Monado history up to commit `<sha>`, then the RiftWalker series. First: `rw/07c0fe1`. |
| `<sha>+rw<N>` | Annotated tag. Series number `N` on the upstream commit `<sha>`. First: `07c0fe1+rw1`. |
| `main` | The same commit as the newest series tag. |

Branches `rw/*` and tags `*+rw*` are never deleted or rewritten, because
older RiftWalker commits point at them. RiftWalker's build sets Monado's
version text to the tag, so applications see, for example, `07c0fe1+rw1`.

## The series on `rw/07c0fe1`

| Patch | Status | What it does |
| --- | --- | --- |
| CV1 Touch rebinding | in `07c0fe1+rw1` | `src/xrt/auxiliary/bindings/rebindings/15-touch_controller_rift_cv1.json`. An application that suggests only `/interaction_profiles/meta/touch_controller_rift_cv1` gets that profile on an Oculus Touch device, with every control, including thumb and trigger proximity. |
| `XR_HTCX_vive_tracker_interaction` with role paths | planned | Tracker roles (`/user/vive_tracker_htcx/role/waist` and the others) for OpenXR applications. |
| Hotplug | planned, maybe not needed | Devices that appear while applications run. Monado's device cache possibly makes a Monado change unnecessary. |

Each patch is one commit with a message that tells what it changes, why, and
how to remove it. To remove a patch, revert its commit, or leave it out when
you rebase.

## Moving to a new upstream commit

```sh
git fetch upstream main
git switch -c rw/<new-sha> <new-sha>
git cherry-pick <first-series-commit>^..rw/<old-sha>
# Leave out the patches that upstream has merged in an equal form.
# Build RiftWalker against the result and run its Monado headless tests.
git tag -a '<new-sha>+rw1' -m 'Monado <new-sha> + RiftWalker series 1'
```

Then RiftWalker moves its `external/monado` submodule to the tag's commit and
sets the version text to the new tag, in one commit.

## Licence

Monado is under the Boost Software License 1.0 (BSL-1.0), with some parts under
other licences (see `LICENSE`, `LICENSES/` and `.reuse/dep5`). This
repository keeps all of these files and every copyright and SPDX line
unchanged. New files carry `Copyright 2026, RiftWalker contributors` and
`SPDX-License-Identifier: BSL-1.0` (for JSON files, in a `.license` file next
to them).
