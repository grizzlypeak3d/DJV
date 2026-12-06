// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UIPy/Bindings.h>

#include <djv/UI/ScopeWidget.h>

#include <ftk/Core/Context.h>

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/vector.h>

namespace nb = nanobind;

namespace djv
{
    namespace python
    {
        void scopeWidget(nb::module_& m)
        {
            using namespace ui;

            nb::class_<ScopeWidget, ftk::IWidget>(m, "ScopeWidget",
                "A scope of a picture, with its graticule.")
                .def(
                    nb::new_(&ScopeWidget::create),
                    nb::arg("context"),
                    nb::arg("parent") = nullptr)
                .def_prop_rw("scope", &ScopeWidget::getScope, &ScopeWidget::setScope)
                .def_prop_rw("scale", &ScopeWidget::getScale, &ScopeWidget::setScale)
                .def("setMarks", &ScopeWidget::setMarks, nb::arg("marks"))
                .def(
                    "setPicture",
                    &ScopeWidget::setPicture,
                    nb::arg("picture"),
                    "Set the picture the scope is of; see "
                    "tl.ui.Viewport.observeScopePicture.");
        }
    }
}
