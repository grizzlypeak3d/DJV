// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/Tooltips.h>

#include <mutex>

namespace djv
{
    namespace ui
    {
        // Generated from docs/tooltips (cmake/Modules/DJVTooltips.cmake).
        const std::map<std::string, std::string>& getDJVTooltips();

        namespace
        {
            std::mutex mutex;

            std::map<std::string, std::string>& added()
            {
                static std::map<std::string, std::string> out;
                return out;
            }
        }

        std::string tooltip(const std::string& name)
        {
            const auto& djv = getDJVTooltips();
            const auto i = djv.find(name);
            if (i != djv.end())
            {
                return i->second;
            }
            std::lock_guard<std::mutex> lock(mutex);
            const auto j = added().find(name);
            // The build checks the names, so a missing one is a name built
            // at run time; it shows as itself rather than as nothing.
            return j != added().end() ? j->second : name;
        }

        void addTooltips(const std::map<std::string, std::string>& value)
        {
            std::lock_guard<std::mutex> lock(mutex);
            for (const auto& i : value)
            {
                added()[i.first] = i.second;
            }
        }
    }
}
