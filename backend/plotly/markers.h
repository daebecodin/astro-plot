/** @file
 * The look of markers.
 */
#pragma once

#include "samples.h"

#include <span>

namespace plots::plotly
{
/// Describe the markers of these entries. A setting that changes from sample to sample becomes a list.
object marker_look(const drawn_item &item, std::span<const entry> entries);
} // namespace plots::plotly
