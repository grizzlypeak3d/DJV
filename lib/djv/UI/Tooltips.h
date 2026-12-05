// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>

#include <map>
#include <string>

namespace djv
{
    namespace ui
    {
        //! The tooltip with the name given, such as "View/Frame". The text is
        //! written in the Markdown files in docs/tooltips and compiled in;
        //! the build checks that every name asked for this way has text, and
        //! that every entry is asked for, so the name is written out here
        //! rather than built. Text made at run time has {0} where a value
        //! goes, for ftk::Format.
        DJV_UI_API std::string tooltip(const std::string& name);

        //! Add tooltips to the ones tooltip() knows, for an application
        //! built on DJV with tooltips of its own.
        DJV_UI_API void addTooltips(const std::map<std::string, std::string>&);
    }
}
