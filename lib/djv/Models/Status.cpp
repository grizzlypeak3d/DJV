// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/Status.h>

namespace djv
{
    namespace models
    {
        std::vector<StatusItem> getStatusItems()
        {
            return
            {
                { "Channels", "Image channels", "View" },
                { "Normalize", "Normalize", "View" },
                { "Negative", "Negative", "View" },
                { "ClippingWarning", "Clipping warning", "View" },
                { "Mirror", "Mirror", "View" },
                { "AspectRatio", "Aspect ratio", "View" },
                { "OCIO", "OCIO", "Color" },
                { "LUT", "LUT", "Color" },
                { "Color", "Color controls", "Color" },
                { "Compare", "Compare", "Compare" },
                { "FrameStore", "Frame store", "FrameStore" },
                { "AudioOffset", "Audio offset", "Audio" },
                { "AudioChannel", "Audio channel", "Audio" }
            };
        }

        std::vector<StatusGroup> getStatusGroups()
        {
            // One letter each, so the letters keep their places: M for
            // compare, as C is color.
            return
            {
                { "View", "V", "View" },
                { "Color", "C", "Color" },
                { "Compare", "M", "Compare" },
                { "FrameStore", "F", "Frame store" },
                { "Audio", "A", "Audio" }
            };
        }

        std::map<std::string, bool> getStatus(const StatusOptions& options)
        {
            const tl::DisplayOptions& display = options.display;
            // Only an adjustment that changes the picture: enabled at its
            // defaults it is neutral, and the renderer skips it or nearly
            // so, so there is nothing to be reminded of.
            tl::Color color = display.color;
            color.enabled = false;
            tl::Levels levels = display.levels;
            levels.enabled = false;
            return
            {
                { "Channels", display.channels != ftk::ChannelDisplay::Color },
                { "Normalize", display.normalize },
                { "Negative", display.negative },
                { "ClippingWarning", options.foreground.clippingWarning.enabled },
                { "Mirror", display.mirror.x || display.mirror.y },
                { "AspectRatio", options.aspectRatio.index != 0 },
                { "OCIO",
                    options.ocio.enabled &&
                    !options.ocio.display.empty() &&
                    !options.ocio.view.empty() },
                { "LUT", options.lut.enabled && !options.lut.fileName.empty() },
                { "Color",
                    (display.color.enabled && color != tl::Color()) ||
                    (display.levels.enabled && levels != tl::Levels()) ||
                    (display.exposure.enabled && display.exposure.exposure != 0.F) ||
                    (display.softClip.enabled && display.softClip.value > 0.F) },
                { "Compare",
                    options.compare != tl::Compare::None &&
                    options.bFiles &&
                    !options.storedFrame },
                // On while a frame is stored, drawn or not: it waits for the
                // next compare mode, after the files it came from are closed
                // too, and an indicator that went dark would hide it (#974).
                { "FrameStore", options.storedFrame },
                { "AudioOffset", options.audioOffset != 0.0 },
                { "AudioChannel", options.audioChannel != -1 }
            };
        }
    }
}
