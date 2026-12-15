// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>
#include <djv/Models/SettingsModel.h>

#include <ftk/UI/IContainer.h>

#include <functional>

namespace tl
{
    class Player;
}

namespace djv
{
    namespace models
    {
        class AnnotationsModel;
        class ColorModel;
        class ExportQueue;
        class FilesModel;
        class MarkersModel;
        class TimeUnitsModel;
        class ViewportModel;
    }

    namespace ui
    {
        //! Export widget.
        class DJV_UI_API_TYPE ExportWidget : public ftk::IContainer
        {
            FTK_NON_COPYABLE(ExportWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::FilesModel>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::ViewportModel>&,
                const std::shared_ptr<models::SettingsModel>&,
                const std::shared_ptr<models::TimeUnitsModel>&,
                const std::shared_ptr<models::AnnotationsModel>&,
                const std::shared_ptr<models::ExportQueue>&,
                const std::shared_ptr<IWidget>& parent);

            ExportWidget();

        public:
            DJV_UI_API virtual ~ExportWidget();

            DJV_UI_API static std::shared_ptr<ExportWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::FilesModel>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::ViewportModel>&,
                const std::shared_ptr<models::SettingsModel>&,
                const std::shared_ptr<models::TimeUnitsModel>&,
                const std::shared_ptr<models::AnnotationsModel>&,
                const std::shared_ptr<models::ExportQueue>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Set the player.
            DJV_UI_API void setPlayer(const std::shared_ptr<tl::Player>&);

            //! Set the markers: a sequence can be exported of their frames
            //! alone, a still for each. Without them it has none to export.
            DJV_UI_API void setMarkersModel(const std::shared_ptr<models::MarkersModel>&);

            //! Set what opens a finished export, from the queue.
            DJV_UI_API void setOpenCallback(const std::function<void(const ftk::Path&)>&);

            //! Export a movie with the current settings, as the Export Movie
            //! button does: it is added to the queue. An existing file is
            //! written over only when asked to: there is no one to answer
            //! the question a script would otherwise be asked. The callback
            //! is called once with whether the movie was written, including
            //! when it could not start.
            DJV_UI_API void exportMovie(
                bool overwrite,
                const std::function<void(bool)>&);

        private:
            std::vector<ftk::ImageInfo> _getInfos() const;
            ftk::Size2I _getDefaultSize() const;
            ftk::Size2I _getWidthSize(int width, bool even) const;
            ftk::Size2I _getExportSize(const models::ExportSettings&) const;
            void _sizeUpdate();
            void _widgetUpdate(const models::ExportSettings&);
            OTIO_NS::TimeRange _getExportRange(models::ExportFileType) const;
            bool _isMarkerFrames(models::ExportFileType) const;
            std::vector<OTIO_NS::RationalTime> _getMarkerFrames() const;
            std::vector<int64_t> _getMarkerFrameNumbers() const;
            void _error(const std::string&);
            void _export(models::ExportFileType);
            void _exportStart(models::ExportFileType);

            FTK_PRIVATE();
        };
    }
}
