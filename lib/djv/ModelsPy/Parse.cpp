// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsPy/Bindings.h>

#include <tlRender/TimelinePy/OTIOCasters.h>

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>

#include <djv/Models/Parse.h>

#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>
#include <nanobind/stl/list.h>
#include <nanobind/stl/map.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/filesystem.h>

namespace nb = nanobind;

namespace djv
{
    namespace python
    {
        void parse(nb::module_& m)
        {
            using namespace models;

            m.def("parseFrameRange", &parseFrameRange, nb::arg("value"));
            m.def("seqWildcard", &seqWildcard, nb::arg("value"));
            m.def(
                "parseTime",
                &parseTime,
                nb::arg("name"),
                nb::arg("value"),
                nb::arg("speed"),
                nb::arg("units"));
        }
    }
}
