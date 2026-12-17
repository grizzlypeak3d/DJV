// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsPy/Bindings.h>

#include <tlRender/TimelinePy/OTIOCasters.h>

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/operators.h>
#include <nanobind/stl/string.h>

#include <djv/Models/ColorModel.h>
#include <djv/Models/ColorTabsModel.h>
#include <djv/Models/ViewportModel.h>

#include <ftk/CorePy/Function.h>
#include <ftk/CorePy/ObservableListInline.h>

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
        void colorTabsModel(nb::module_& m)
        {
            using namespace models;

            nb::class_<ColorTab>(m, "ColorTab", "What a tab of the Color tool holds.")
                .def(nb::init<>())
                .def_rw("name", &ColorTab::name)
                .def_rw("ocio", &ColorTab::ocio)
                .def_rw("extColorSpaces", &ColorTab::extColorSpaces)
                .def_rw("lut", &ColorTab::lut)
                .def_rw("color", &ColorTab::color)
                .def_rw("levels", &ColorTab::levels)
                .def_rw("exposure", &ColorTab::exposure)
                .def_rw("softClip", &ColorTab::softClip)
                .def(nb::self == nb::self)
                .def(nb::self != nb::self);
            ftk::python::observableList<ColorTab>(m, "ColorTab");

            nb::class_<ColorTabsModel>(
                m, "ColorTabsModel",
                "Tabs of color settings, to switch between.")
                .def(
                    nb::new_(&ColorTabsModel::create),
                    nb::arg("settings"),
                    nb::arg("colorModel"),
                    nb::arg("viewportModel"))
                .def("save", &ColorTabsModel::save)
                .def_prop_ro("tabs", &ColorTabsModel::getTabs, nb::rv_policy::copy)
                .def_prop_ro("observeTabs", &ColorTabsModel::observeTabs)
                .def_prop_rw("current", &ColorTabsModel::getCurrent, &ColorTabsModel::setCurrent)
                .def_prop_ro("observeCurrent", &ColorTabsModel::observeCurrent)
                .def("next", &ColorTabsModel::next)
                .def("prev", &ColorTabsModel::prev)
                .def("add", &ColorTabsModel::add)
                .def("close", &ColorTabsModel::close, nb::arg("index"))
                .def("closeOthers", &ColorTabsModel::closeOthers)
                .def("closeLoses", &ColorTabsModel::closeLoses)
                .def("closeOthersLoses", &ColorTabsModel::closeOthersLoses)
                .def("rename", &ColorTabsModel::rename, nb::arg("index"), nb::arg("name"));

            m.def("getColorTabLabels", &getColorTabLabels, nb::arg("tabs"));
        }
    }
}
