// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// The single source of truth for what this mod is called and which build it is.
// Everything else derives from here: what the mod says out loud, the version
// resource stamped into the DLL, the install manifest, the release folder and
// the name of the zip. Nothing else may hardcode a version.
//
// The three numbers are the only thing to edit. WTTB_VERSION is assembled from
// them rather than written out again, so the spoken version and the one the
// installer reads off the binary cannot drift apart -- which is exactly the
// drift build-release.ps1 had to warn about in the previous mod.
#define WTTB_NAME "Walking Through the Black"

#define WTTB_VERSION_MAJOR 0
#define WTTB_VERSION_MINOR 2
#define WTTB_VERSION_PATCH 0

#define WTTB_STRINGIFY_(x) #x
#define WTTB_STRINGIFY(x)  WTTB_STRINGIFY_(x)

#define WTTB_VERSION \
    WTTB_STRINGIFY(WTTB_VERSION_MAJOR) "." \
    WTTB_STRINGIFY(WTTB_VERSION_MINOR) "." \
    WTTB_STRINGIFY(WTTB_VERSION_PATCH)
