// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsPy/Bindings.h>

#include <tlRender/TimelinePy/OTIOCasters.h>

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/string.h>

#include <djv/Models/ViewportModel.h>

#include <ftk/CorePy/Bindings.h>
#include <ftk/UI/Settings.h>
#include <ftk/Core/Context.h>

#include <djv/ModelsPy/Function.h>
#include <nanobind/operators.h>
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
        void viewportModel(nb::module_& m)
        {
            using namespace models;

            nb::class_<AspectRatioOptions>(m, "AspectRatioOptions")
                .def(nb::init())
                .def_rw("index", &AspectRatioOptions::index)
                .def_rw("options", &AspectRatioOptions::options)
                .def(nanobind::self == nanobind::self)
                .def(nanobind::self != nanobind::self);

            FTK_ENUM_PY(m, HUDItem);
            FTK_ENUM_BIND(m, HUDItem);

            FTK_ENUM_PY(m, HUDPos);
            FTK_ENUM_BIND(m, HUDPos);

            FTK_ENUM_PY(m, ColorPickerFormat);
            FTK_ENUM_BIND(m, ColorPickerFormat);

            FTK_ENUM_PY(m, ColorPickerSource);
            FTK_ENUM_BIND(m, ColorPickerSource);

            nb::class_<ColorPickerOptions>(m, "ColorPickerOptions")
                .def(nb::init<>())
                .def_rw("sampleSize", &ColorPickerOptions::sampleSize)
                .def_rw("format", &ColorPickerOptions::format)
                .def_rw("source", &ColorPickerOptions::source)
                .def(nb::self == nb::self)
                .def(nb::self != nb::self);
            ftk::python::observable<ColorPickerOptions>(m, "ColorPickerOptions");
            m.def("getColorPickerSampleSizes", &getColorPickerSampleSizes);
            m.def("getColorPickerSampleLabel", &getColorPickerSampleLabel, nb::arg("value"));
            m.def(
                "getColorPickerText",
                &getColorPickerText,
                nb::arg("color"),
                nb::arg("format"),
                nb::arg("width") = 0);

            nb::class_<HUDOptions>(m, "HUDOptions")
                .def(nb::init())
                .def_rw("enabled", &HUDOptions::enabled)
                .def_rw("items", &HUDOptions::items)
                .def(nanobind::self == nanobind::self)
                .def(nanobind::self != nanobind::self);

            ftk::python::observable<ftk::ImageOptions>(m, "ImageOptions");
            ftk::python::observable<AspectRatioOptions>(m, "AspectRatioOptions");
            ftk::python::observable<HUDOptions>(m, "HUDOptions");

            nb::class_<ViewportModel>(m, "ViewportModel")
                .def(
                    nb::new_(&ViewportModel::create),
                    nb::arg("context"),
                    nb::arg("settings"))
                .def("save", &ViewportModel::save)
                .def_prop_rw("imageOptions", &ViewportModel::getImageOptions, &ViewportModel::setImageOptions, nb::rv_policy::copy)
                .def_prop_ro("observeImageOptions", &ViewportModel::observeImageOptions)
                .def_prop_rw("displayOptions", &ViewportModel::getDisplayOptions, &ViewportModel::setDisplayOptions, nb::rv_policy::copy)
                .def_prop_ro("observeDisplayOptions", &ViewportModel::observeDisplayOptions)
                .def_prop_rw("aspectRatioOptions", &ViewportModel::getAspectRatioOptions, &ViewportModel::setAspectRatioOptions, nb::rv_policy::copy)
                .def_prop_ro("observeAspectRatioOptions", &ViewportModel::observeAspectRatioOptions)
                .def_prop_rw("backgroundOptions", &ViewportModel::getBackgroundOptions, &ViewportModel::setBackgroundOptions, nb::rv_policy::copy)
                .def_prop_ro("observeBackgroundOptions", &ViewportModel::observeBackgroundOptions)
                .def_prop_rw("foregroundOptions", &ViewportModel::getForegroundOptions, &ViewportModel::setForegroundOptions, nb::rv_policy::copy)
                .def_prop_ro("observeForegroundOptions", &ViewportModel::observeForegroundOptions)
                .def_prop_rw("hudOptions", &ViewportModel::getHUDOptions, &ViewportModel::setHUDOptions, nb::rv_policy::copy)
                .def_prop_ro("observeHUDOptions", &ViewportModel::observeHUDOptions)
                .def_prop_rw("colorPickerOptions", &ViewportModel::getColorPickerOptions, &ViewportModel::setColorPickerOptions, nb::rv_policy::copy)
                .def_prop_ro("observeColorPickerOptions", &ViewportModel::observeColorPickerOptions)
                .def_prop_rw("hdrTransfer", &ViewportModel::getHDRTransfer, &ViewportModel::setHDRTransfer)
                .def_prop_rw("hdrWhite", &ViewportModel::getHDRWhite, &ViewportModel::setHDRWhite)
                .def_prop_ro("observeHDRWhite", &ViewportModel::observeHDRWhite)
                .def_prop_rw("dither", &ViewportModel::getDither, &ViewportModel::setDither)
                .def_prop_ro("observeDither", &ViewportModel::observeDither);
        }
    }
}
