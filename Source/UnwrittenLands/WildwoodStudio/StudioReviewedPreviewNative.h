#pragma once
#include "StudioPreviewV2Contract.h"

namespace WildwoodStudio {
// Validated once against the private launcher manifest, actual module file,
// exact build revision and isolated command scope. Public/default remains off.
ReviewedPreview::Mask ReviewedV2CommandMask();
bool ReviewedV2Requested();
}
