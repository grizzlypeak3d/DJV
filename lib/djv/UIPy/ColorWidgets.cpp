// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UIPy/Bindings.h>

#include <tlRender/TimelinePy/OTIOCasters.h>

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>

#include <djv/UI/ColorTabsWidget.h>
#include <djv/UI/ColorWidgets.h>

#include <tlRender/UI/Viewport.h>

#include <djv/Models/ColorModel.h>
#include <djv/Models/ColorTabsModel.h>
#include <djv/Models/OCIOModel.h>
#include <djv/Models/ViewportModel.h>

#include <ftk/UI/CheckBox.h>
#include <ftk/UI/Settings.h>

#include <ftk/Core/Context.h>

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
        void colorWidgets(nb::module_& m)
        {
            using namespace ui;

            nb::class_<OCIOConfigWidget, ftk::IContainer>(
                m, "OCIOConfigWidget",
                "The OpenColorIO configuration.")
                .def(
                    nb::new_(&OCIOConfigWidget::create),
                    nb::arg("context"),
                    nb::arg("ocioModel"),
                    nb::arg("parent") = nullptr)
                .def_prop_ro("enabledCheckBox", &OCIOConfigWidget::getEnabledCheckBox);

            nb::class_<ColorInputWidget, ftk::IContainer>(
                m, "ColorInputWidget",
                "The input color space, and the ones assigned to extensions.")
                .def(
                    nb::new_(&ColorInputWidget::create),
                    nb::arg("context"),
                    nb::arg("colorModel"),
                    nb::arg("ocioModel"),
                    nb::arg("parent") = nullptr);

            nb::class_<ColorTabsWidget, ftk::IContainer>(
                m, "ColorTabsWidget",
                "The tabs of the Color tool.")
                .def(
                    nb::new_(&ColorTabsWidget::create),
                    nb::arg("context"),
                    nb::arg("colorTabsModel"),
                    nb::arg("parent") = nullptr);

            nb::class_<LUTWidget, ftk::IContainer>(
                m, "LUTWidget",
                "The LUT, of those in its directory.")
                .def(
                    nb::new_(&LUTWidget::create),
                    nb::arg("context"),
                    nb::arg("colorModel"),
                    nb::arg("parent") = nullptr);

            nb::class_<LookWidget, ftk::IContainer>(
                m, "LookWidget",
                "The look: the LUT and the OpenColorIO look.")
                .def(
                    nb::new_(&LookWidget::create),
                    nb::arg("context"),
                    nb::arg("colorModel"),
                    nb::arg("ocioModel"),
                    nb::arg("parent") = nullptr);

            nb::class_<AdjustWidget, ftk::IContainer>(
                m, "AdjustWidget",
                "The adjustments, added one at a time.")
                .def(
                    nb::new_(&AdjustWidget::create),
                    nb::arg("context"),
                    nb::arg("settings"),
                    nb::arg("viewportModel"),
                    nb::arg("parent") = nullptr)
                .def(
                    "setViewport",
                    &AdjustWidget::setViewport,
                    nb::arg("viewport"),
                    "Set the viewport whose picture the levels' histogram "
                    "is of, or None for an empty histogram.");

            nb::class_<ColorDisplayWidget, ftk::IContainer>(
                m, "ColorDisplayWidget",
                "The viewport's display and view, and a calibration LUT.")
                .def(
                    nb::new_(&ColorDisplayWidget::create),
                    nb::arg("context"),
                    nb::arg("colorModel"),
                    nb::arg("ocioModel"),
                    nb::arg("parent") = nullptr);
        }
    }
}
