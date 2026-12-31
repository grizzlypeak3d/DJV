// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/Parse.h>

#include <tlRender/Timeline/Util.h>

#include <ftk/Core/Format.h>

#include <algorithm>
#include <cctype>
#include <optional>
#include <stdexcept>

namespace djv
{
    namespace models
    {
        std::string seqWildcard(const std::string& value)
        {
            // The file's name starts after the last separator.
            const size_t sep = value.find_last_of("/\\");
            const size_t name = std::string::npos == sep ? 0 : sep + 1;
            // The last "%d", "%4d" or "%04d" in it, with no letter or
            // digit after it: "100%done.exr" is a name.
            for (size_t d = value.size(); d > name; --d)
            {
                if (value[d - 1] != 'd' ||
                    (d < value.size() &&
                     std::isalnum(static_cast<unsigned char>(value[d]))))
                {
                    continue;
                }
                size_t i = d - 1;
                while (i > name && value[i - 1] >= '0' && value[i - 1] <= '9')
                {
                    --i;
                }
                if (i > name && '%' == value[i - 1])
                {
                    const std::string digits = value.substr(i, d - 1 - i);
                    // A zero in front is what pads with zeros; a width
                    // alone pads with spaces, which no file name has.
                    size_t pad = 1;
                    if (digits.size() > 1 && '0' == digits[0])
                    {
                        pad = std::clamp(
                            static_cast<size_t>(std::atoi(digits.c_str())),
                            static_cast<size_t>(1),
                            static_cast<size_t>(32));
                    }
                    return
                        value.substr(0, i - 1) +
                        std::string(pad, '#') +
                        value.substr(d);
                }
            }
            return value;
        }

        ftk::RangeI64 parseFrameRange(const std::string& value)
        {
            std::optional<ftk::RangeI64> out;
            const size_t i = value.find('-', 1);
            if (i != std::string::npos && i + 1 < value.size())
            {
                const std::string startStr = value.substr(0, i);
                const std::string endStr = value.substr(i + 1);
                try
                {
                    size_t startEnd = 0;
                    size_t endEnd = 0;
                    const int64_t start = std::stoll(startStr, &startEnd);
                    const int64_t end = std::stoll(endStr, &endEnd);
                    // Both halves have to be used up, so that trailing
                    // rubbish is rejected rather than quietly dropped.
                    if (startEnd == startStr.size() && endEnd == endStr.size())
                    {
                        out = ftk::RangeI64(start, end);
                    }
                }
                catch (const std::exception&)
                {}
            }
            if (!out.has_value())
            {
                throw std::runtime_error(
                    ftk::Format("Cannot parse the frame range: \"{0}\", "
                        "expected a range such as \"1-100\"").
                        arg(value));
            }
            return out.value();
        }

        OTIO_NS::RationalTime parseTime(
            const std::string& name,
            const std::string& value,
            double speed,
            tl::TimeUnits units)
        {
            const auto out = tl::textToTime(value, speed, units);
            if (!out.has_value())
            {
                throw std::runtime_error(
                    ftk::Format("Cannot parse the {0}: \"{1}\", expected a "
                        "time in {2}").
                        arg(name).
                        arg(value).
                        arg(tl::getLabel(units)));
            }
            return out.value();
        }
    }
}
