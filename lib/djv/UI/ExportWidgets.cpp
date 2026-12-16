// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/ExportWidgets.h>

#include <djv/UI/Tooltips.h>

#include <djv/Models/MarkersModel.h>
#include <djv/Models/TimeUnitsModel.h>

#include <tlRender/Timeline/Player.h>

#include <tlRender/IO/System.h>
#if defined(TLRENDER_FFMPEG_PLUGIN)
#include <tlRender/IO/FFmpeg.h>
#include <tlRender/IO/FFmpegCmd.h>
#endif // TLRENDER_FFMPEG_PLUGIN

#include <ftk/UI/CheckBox.h>
#include <ftk/UI/ComboBox.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/LineEdit.h>
#include <ftk/UI/PushButton.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/Path.h>
#include <ftk/Core/String.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>

namespace djv
{
    namespace ui
    {
        namespace
        {
            const std::vector<std::string> imageExts =
            {
                ".exr",
                ".png",
                ".tif",
                ".tiff",
                ".jpg",
                ".jpeg"
            };

            const std::vector<std::string> movieExts =
            {
                ".mov",
                ".mp4",
                ".mkv",
                ".m4v",
                ".gif"
            };

            const std::vector<std::string> movieAudioCodecs =
            {
                "aac",
                "ac3",
                "alac",
                "flac",
                "opus",
                "pcm_s16le",
                "pcm_s24le",
                "pcm_f32le"
            };

            std::vector<std::string> getImageExts(const std::shared_ptr<ftk::Context>& context)
            {
                std::vector<std::string> out;
                auto ioSystem = context->getSystem<tl::WriteSystem>();
                for (const auto& ext : ioSystem->getExts(static_cast<int>(tl::FileType::Seq)))
                {
                    if (std::find(imageExts.begin(), imageExts.end(), ext) != imageExts.end())
                    {
                        out.push_back(ext);
                    }
                }
                return out;
            }

            std::vector<std::string> getMovieExts(const std::shared_ptr<ftk::Context>& context)
            {
                std::vector<std::string> out;
                auto ioSystem = context->getSystem<tl::WriteSystem>();
                for (const auto& ext : ioSystem->getExts(static_cast<int>(tl::FileType::Media)))
                {
                    if (std::find(movieExts.begin(), movieExts.end(), ext) != movieExts.end())
                    {
                        out.push_back(ext);
                    }
                }
                return out;
            }

            std::string getFileNameTooltip(models::ExportFileType fileType)
            {
                switch (fileType)
                {
                case models::ExportFileType::Image: return tooltip("Export/ImageFileName");
                case models::ExportFileType::Seq: return tooltip("Export/SequenceFileName");
                default: break;
                }
                return tooltip("Export/MovieFileName");
            }
        }

        std::string getExportFileName(
            const models::ExportSettings& options,
            models::ExportFileType fileType,
            int64_t frame)
        {
            std::string out;
            switch (fileType)
            {
            case models::ExportFileType::Image:
                out = options.imageFileName + options.imageExt;
                break;
            case models::ExportFileType::Seq:
                out = options.seqFileName + options.seqExt;
                break;
            case models::ExportFileType::Movie:
                out = options.movieFileName + options.movieExt;
                break;
            default: break;
            }
            const ftk::Path path(out);
            if (models::isFrameTemplate(path))
            {
                out = path.getFrame(frame, true);
            }
            return out;
        }

        namespace
        {
            // Check whether any frame of the sequence exists on disk.
            bool getSeqExists(
                const models::ExportSettings& options,
                const OTIO_NS::TimeRange& range)
            {
                bool out = false;
                const int64_t start = range.start_time().value();
                const int64_t end = range.end_time_inclusive().value();
                const ftk::Path path(options.seqFileName + options.seqExt);
                const std::string base = path.getBase();
                const std::string ext = path.getExt();
                std::error_code ec;
                // The Path helpers throughout: everything else here is
                // UTF-8, and a plain conversion goes through the code page
                // the system happens to be set to, which a name outside it
                // has no mapping in.
                for (const auto& entry :
                    std::filesystem::directory_iterator(
                        ftk::toFileSystem(options.dir), ec))
                {
                    const std::string fileName = ftk::fromFileSystem(entry.path().filename());
                    if (fileName.size() > base.size() + ext.size() &&
                        0 == fileName.compare(0, base.size(), base) &&
                        0 == fileName.compare(
                            fileName.size() - ext.size(),
                            ext.size(),
                            ext))
                    {
                        const std::string digits = fileName.substr(
                            base.size(),
                            fileName.size() - base.size() - ext.size());
                        const bool isDigits = !digits.empty() && std::all_of(
                            digits.begin(),
                            digits.end(),
                            [](unsigned char c) { return std::isdigit(c); });
                        if (isDigits)
                        {
                            const int64_t frame = std::atoll(digits.c_str());
                            if (frame >= start &&
                                frame <= end &&
                                fileName == getExportFileName(
                                    options,
                                    models::ExportFileType::Seq,
                                    frame))
                            {
                                out = true;
                                break;
                            }
                        }
                    }
                }
                return out;
            }

            std::string getRangeText(
                const OTIO_NS::TimeRange& range,
                const std::shared_ptr<models::TimeUnitsModel>& timeUnitsModel)
            {
                // Two lines, the span and then how much of it there is: on
                // one line, it was the widest thing in the Export tool.
                return ftk::Format("{0} - {1}\n{2} frames @ {3}").
                    arg(timeUnitsModel->getLabel(range.start_time())).
                    arg(timeUnitsModel->getLabel(range.end_time_inclusive())).
                    arg(static_cast<int64_t>(range.duration().value())).
                    arg(range.duration().rate(), 2);
            }
        }

        bool getExportExists(
            const models::ExportSettings& options,
            models::ExportFileType fileType,
            const OTIO_NS::TimeRange& range)
        {
            bool out = false;
            switch (fileType)
            {
            case models::ExportFileType::Seq:
                // Any frame of the range, since the export writes all of
                // them and overwrites whichever are already there.
                out = getSeqExists(options, range);
                break;
            default:
            {
                const std::string fileName = getExportFileName(
                    options,
                    fileType,
                    static_cast<int64_t>(range.start_time().value()));
                if (!fileName.empty())
                {
                    out = std::filesystem::exists(ftk::toFileSystem(
                        ftk::Path(options.dir, fileName).get()));
                }
                break;
            }
            }
            return out;
        }

        std::vector<int64_t> getMarkerFrameNumbers(
            const std::vector<OTIO_NS::RationalTime>& frames,
            const tl::MediaTimeMap& map)
        {
            std::vector<int64_t> out;
            for (const auto& frame : frames)
            {
                out.push_back(static_cast<int64_t>(map.toMedia(frame).value()));
            }
            return out;
        }

        bool getExportExists(
            const models::ExportSettings& options,
            const std::vector<int64_t>& frameNumbers)
        {
            for (const int64_t frame : frameNumbers)
            {
                const std::string fileName = getExportFileName(
                    options,
                    models::ExportFileType::Seq,
                    frame);
                if (!fileName.empty() &&
                    std::filesystem::exists(ftk::toFileSystem(
                        ftk::Path(options.dir, fileName).get())))
                {
                    return true;
                }
            }
            return false;
        }

        IExportWidget::~IExportWidget()
        {}

        struct ImageExportWidget::Private
        {
            std::shared_ptr<tl::Player> player;
            std::shared_ptr<models::SettingsModel> settings;
            std::vector<std::string> exts;

            std::shared_ptr<ftk::LineEdit> fileNameEdit;
            std::shared_ptr<ftk::ComboBox> extComboBox;
            std::shared_ptr<ftk::Label> fileLabel;
            std::shared_ptr<ftk::PushButton> exportButton;
            std::shared_ptr<ftk::VerticalLayout> layout;

            std::shared_ptr<ftk::Observer<models::ExportSettings> > settingsObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::RationalTime> > currentTimeObserver;
        };

        void ImageExportWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            IExportWidget::_init(context, "djv::app::ImageExportWidget", parent);
            FTK_P();

            p.settings = settingsModel;
            p.exts = getImageExts(context);

            p.fileNameEdit = ftk::LineEdit::create(context);
            p.fileNameEdit->setHStretch(ftk::Stretch::Expanding);
            p.fileNameEdit->setTooltip(getFileNameTooltip(
                models::ExportFileType::Image));
            ftk::setScreenshotTag(p.fileNameEdit, "Export.ImageFileName");
            p.extComboBox = ftk::ComboBox::create(context, p.exts);
            p.extComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.extComboBox, "Export.ImageExt");

            p.fileLabel = ftk::Label::create(context);
            // A long name, or the two a sequence shows, would otherwise widen
            // the whole tools panel. The full text is in the tooltip.
            p.fileLabel->setElide(true, ftk::ElideMode::Middle);
            p.fileLabel->setHStretch(ftk::Stretch::Expanding);

            p.exportButton = ftk::PushButton::create(context, "Export Image");
            ftk::setScreenshotTag(p.exportButton, "Export.ImageExport");
            p.exportButton->setTooltip(
                tooltip("Export/ImageExport"));

            p.layout = ftk::VerticalLayout::create(context);

            _setWidget(p.layout);
            // No margin: the rows go on from the export widget's own, as
            // one form.
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            auto formLayout = ftk::FormLayout::create(context, p.layout);
            formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            formLayout->addRow("File name:", p.fileNameEdit);
            formLayout->addRow("Extension:", p.extComboBox);
            ftk::setScreenshotTag(p.fileLabel, "Export.ImageFile");
            formLayout->addRow("Output:", p.fileLabel);
            p.layout->addSpacer(ftk::SizeRole::Spacing);
            p.exportButton->setParent(p.layout);
            // The menu's still is set up here: nothing else says where it
            // goes or in what format.
            auto stillLabel = ftk::Label::create(
                context,
                "File > Export Still uses this directory and extension.",
                p.layout);
            stillLabel->setWrap(36);
            stillLabel->setWrapToFit(true);
            stillLabel->setTextRole(ftk::ColorRole::TextDisabled);
            ftk::setScreenshotTag(stillLabel, "Export.StillNote");

            p.settingsObserver = ftk::Observer<models::ExportSettings>::create(
                p.settings->observeExport(),
                [this](const models::ExportSettings& value)
                {
                    FTK_P();
                    auto options = value;
                    if (models::splitExt(options.imageFileName, options.imageExt, p.exts))
                    {
                        p.settings->setExport(options);
                        return;
                    }
                    if (p.fileNameEdit->getText() != value.imageFileName)
                    {
                        p.fileNameEdit->setText(value.imageFileName);
                    }
                    const auto j = std::find(p.exts.begin(), p.exts.end(), value.imageExt);
                    p.extComboBox->setCurrentIndex(j != p.exts.end() ? (j - p.exts.begin()) : -1);
                    _infoUpdate();
                });

            p.fileNameEdit->setCallback(
                [this](const std::string& value)
                {
                    FTK_P();
                    auto options = p.settings->getExport();
                    options.imageFileName = value;
                    models::splitExt(options.imageFileName, options.imageExt, p.exts);
                    p.settings->setExport(options);
                    if (p.fileNameEdit->getText() != options.imageFileName)
                    {
                        p.fileNameEdit->setText(options.imageFileName);
                    }
                });

            p.extComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.exts.size()))
                    {
                        auto options = p.settings->getExport();
                        options.imageExt = p.exts[value];
                        p.settings->setExport(options);
                    }
                });

            p.fileNameEdit->setTextChangedCallback(
                [this](const std::string&)
                {
                    _infoUpdate();
                });
        }

        ImageExportWidget::ImageExportWidget() :
            _p(new Private)
        {}

        ImageExportWidget::~ImageExportWidget()
        {}

        std::shared_ptr<ImageExportWidget> ImageExportWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ImageExportWidget>(new ImageExportWidget);
            out->_init(context, settingsModel, parent);
            return out;
        }

        void ImageExportWidget::setPlayer(const std::shared_ptr<tl::Player>& value)
        {
                FTK_P();
                p.player = value;
                _infoUpdate();
                if (value)
                {
                    p.currentTimeObserver = ftk::Observer<OTIO_NS::RationalTime>::create(
                        value->observeCurrentTime(),
                        [this](const OTIO_NS::RationalTime&)
                        {
                            _infoUpdate();
                        });
                }
                else
                {
                    p.currentTimeObserver.reset();
                    _infoUpdate();
                }
        }

        void ImageExportWidget::setExportCallback(const std::function<void(void)>& value)
        {
            _p->exportButton->setClickedCallback(value);
        }

        void ImageExportWidget::_infoUpdate()
        {
            FTK_P();
            // From the text being typed rather than the setting, which only
            // changes once the edit is committed, so that what is wrong with
            // a name shows while it is being typed.
            auto options = p.settings->getExport();
            options.imageFileName = p.fileNameEdit->getText();
            models::splitExt(options.imageFileName, options.imageExt, p.exts);
            const std::string error = models::getFileNameError(
                options.imageFileName,
                options.imageExt,
                models::ExportFileType::Image,
                p.exts);
            std::string fileText = error.empty() ? "-" : error;
            if (p.player && error.empty())
            {
                fileText = getExportFileName(
                    options,
                    models::ExportFileType::Image,
                    static_cast<int64_t>(p.player->getCurrentTime().value()));
            }
            p.fileLabel->setText(fileText);
            p.fileLabel->setTooltip(fileText);
            p.fileLabel->setTextRole(error.empty() ?
                ftk::ColorRole::Text :
                ftk::ColorRole::Red);
            p.exportButton->setEnabled(p.player && error.empty());
        }

        struct SeqExportWidget::Private
        {
            std::shared_ptr<tl::Player> player;
            std::shared_ptr<models::SettingsModel> settings;
            std::shared_ptr<models::TimeUnitsModel> timeUnitsModel;
            std::vector<std::string> exts;

            std::weak_ptr<models::MarkersModel> markersModel;

            std::shared_ptr<ftk::LineEdit> fileNameEdit;
            std::shared_ptr<ftk::ComboBox> extComboBox;
            std::shared_ptr<ftk::ComboBox> framesComboBox;
            std::shared_ptr<ftk::Label> fileLabel;
            std::shared_ptr<ftk::Label> rangeLabel;
            std::shared_ptr<ftk::PushButton> exportButton;
            std::shared_ptr<ftk::VerticalLayout> layout;

            std::shared_ptr<ftk::Observer<models::ExportSettings> > settingsObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::TimeRange> > inOutRangeObserver;
            std::shared_ptr<ftk::Observer<tl::TimeUnits> > timeUnitsObserver;
            std::shared_ptr<ftk::ListObserver<models::ReviewMarker> > markersObserver;
        };

        void SeqExportWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<models::TimeUnitsModel>& timeUnitsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            IExportWidget::_init(context, "djv::app::SeqExportWidget", parent);
            FTK_P();

            p.settings = settingsModel;
            p.timeUnitsModel = timeUnitsModel;
            p.exts = getImageExts(context);

            p.fileNameEdit = ftk::LineEdit::create(context);
            p.fileNameEdit->setHStretch(ftk::Stretch::Expanding);
            p.fileNameEdit->setTooltip(getFileNameTooltip(
                models::ExportFileType::Seq));
            ftk::setScreenshotTag(p.fileNameEdit, "Export.SeqFileName");
            p.extComboBox = ftk::ComboBox::create(context, p.exts);
            p.extComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.extComboBox, "Export.SeqExt");
            p.framesComboBox = ftk::ComboBox::create(
                context,
                models::getExportSeqFramesLabels());
            p.framesComboBox->setHStretch(ftk::Stretch::Expanding);
            p.framesComboBox->setTooltip(tooltip("Export/SequenceFrames"));
            ftk::setScreenshotTag(p.framesComboBox, "Export.SeqFrames");

            p.fileLabel = ftk::Label::create(context);
            // A long name, or the two a sequence shows, would otherwise widen
            // the whole tools panel. The full text is in the tooltip.
            p.fileLabel->setElide(true, ftk::ElideMode::Middle);
            p.fileLabel->setHStretch(ftk::Stretch::Expanding);
            p.rangeLabel = ftk::Label::create(context);

            p.exportButton = ftk::PushButton::create(context, "Export Sequence");
            ftk::setScreenshotTag(p.exportButton, "Export.SeqExport");
            p.exportButton->setTooltip(
                tooltip("Export/SequenceExport"));

            p.layout = ftk::VerticalLayout::create(context);

            _setWidget(p.layout);
            // No margin: the rows go on from the export widget's own, as
            // one form.
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            auto formLayout = ftk::FormLayout::create(context, p.layout);
            formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            formLayout->addRow("File name:", p.fileNameEdit);
            formLayout->addRow("Extension:", p.extComboBox);
            formLayout->addRow("Frames:", p.framesComboBox);
            ftk::setScreenshotTag(p.fileLabel, "Export.SeqFile");
            formLayout->addRow("Output:", p.fileLabel);
            ftk::setScreenshotTag(p.rangeLabel, "Export.SeqRange");
            formLayout->addRow("Range:", p.rangeLabel);
            p.layout->addSpacer(ftk::SizeRole::Spacing);
            p.exportButton->setParent(p.layout);

            p.settingsObserver = ftk::Observer<models::ExportSettings>::create(
                p.settings->observeExport(),
                [this](const models::ExportSettings& value)
                {
                    FTK_P();
                    auto options = value;
                    if (models::splitExt(options.seqFileName, options.seqExt, p.exts))
                    {
                        p.settings->setExport(options);
                        return;
                    }
                    if (p.fileNameEdit->getText() != value.seqFileName)
                    {
                        p.fileNameEdit->setText(value.seqFileName);
                    }
                    const auto j = std::find(p.exts.begin(), p.exts.end(), value.seqExt);
                    p.extComboBox->setCurrentIndex(j != p.exts.end() ? (j - p.exts.begin()) : -1);
                    p.framesComboBox->setCurrentIndex(static_cast<int>(value.seqFrames));
                    _infoUpdate();
                });

            p.timeUnitsObserver = ftk::Observer<tl::TimeUnits>::create(
                p.timeUnitsModel->observeTimeUnits(),
                [this](tl::TimeUnits)
                {
                    _infoUpdate();
                });

            p.framesComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    auto options = p.settings->getExport();
                    options.seqFrames = static_cast<models::ExportSeqFrames>(value);
                    p.settings->setExport(options);
                });

            p.fileNameEdit->setCallback(
                [this](const std::string& value)
                {
                    FTK_P();
                    auto options = p.settings->getExport();
                    options.seqFileName = value;
                    models::splitExt(options.seqFileName, options.seqExt, p.exts);
                    p.settings->setExport(options);
                    if (p.fileNameEdit->getText() != options.seqFileName)
                    {
                        p.fileNameEdit->setText(options.seqFileName);
                    }
                });

            p.extComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.exts.size()))
                    {
                        auto options = p.settings->getExport();
                        options.seqExt = p.exts[value];
                        p.settings->setExport(options);
                    }
                });

            p.fileNameEdit->setTextChangedCallback(
                [this](const std::string&)
                {
                    _infoUpdate();
                });
        }

        SeqExportWidget::SeqExportWidget() :
            _p(new Private)
        {}

        SeqExportWidget::~SeqExportWidget()
        {}

        std::shared_ptr<SeqExportWidget> SeqExportWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<models::TimeUnitsModel>& timeUnitsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<SeqExportWidget>(new SeqExportWidget);
            out->_init(context, settingsModel, timeUnitsModel, parent);
            return out;
        }

        void SeqExportWidget::setPlayer(const std::shared_ptr<tl::Player>& value)
        {
                FTK_P();
                p.player = value;
                _infoUpdate();
                if (value)
                {
                    p.inOutRangeObserver = ftk::Observer<OTIO_NS::TimeRange>::create(
                        value->observeInOutRange(),
                        [this](const OTIO_NS::TimeRange&)
                        {
                            _infoUpdate();
                        });
                }
                else
                {
                    p.inOutRangeObserver.reset();
                    _infoUpdate();
                }
        }

        void SeqExportWidget::setMarkersModel(const std::shared_ptr<models::MarkersModel>& value)
        {
            FTK_P();
            p.markersModel = value;
            p.markersObserver.reset();
            if (value)
            {
                p.markersObserver = ftk::ListObserver<models::ReviewMarker>::create(
                    value->observeMarkers(),
                    [this](const std::vector<models::ReviewMarker>&)
                    {
                        _infoUpdate();
                    });
            }
            else
            {
                _infoUpdate();
            }
        }

        void SeqExportWidget::setExportCallback(const std::function<void(void)>& value)
        {
            _p->exportButton->setClickedCallback(value);
        }

        void SeqExportWidget::_infoUpdate()
        {
            FTK_P();
            // From the text being typed rather than the setting, which only
            // changes once the edit is committed, so that what is wrong with
            // a name shows while it is being typed.
            auto options = p.settings->getExport();
            options.seqFileName = p.fileNameEdit->getText();
            models::splitExt(options.seqFileName, options.seqExt, p.exts);
            const std::string error = models::getFileNameError(
                options.seqFileName,
                options.seqExt,
                models::ExportFileType::Seq,
                p.exts);
            std::string fileText = error.empty() ? "-" : error;
            std::string rangeText = "-";
            // The markers' frames in place of every frame: the first file
            // and the last are theirs, and how many there are is said where
            // the frame count is.
            const bool markers = models::ExportSeqFrames::Markers == options.seqFrames;
            bool frames = true;
            if (p.player)
            {
                const OTIO_NS::TimeRange range = p.player->getInOutRange();
                int64_t first = static_cast<int64_t>(range.start_time().value());
                int64_t last = static_cast<int64_t>(range.end_time_inclusive().value());
                rangeText = getRangeText(range, p.timeUnitsModel);
                if (markers)
                {
                    // Named with the frames' own numbers, and the range
                    // said in their times, as the time counter says it.
                    std::vector<int64_t> markerFrames;
                    tl::MediaTimeMap map;
                    if (auto markersModel = p.markersModel.lock())
                    {
                        map = markersModel->getTimeMap();
                        markerFrames = getMarkerFrameNumbers(
                            models::getMarkerFrames(markersModel->getMarkers(), range),
                            map);
                    }
                    frames = !markerFrames.empty();
                    if (frames)
                    {
                        first = markerFrames.front();
                        last = markerFrames.back();
                    }
                    const OTIO_NS::TimeRange shown =
                        p.timeUnitsModel->isStartAtZero() ? range : map.toMedia(range);
                    rangeText = ftk::Format("{0} - {1}\n{2}").
                        arg(p.timeUnitsModel->getLabel(shown.start_time())).
                        arg(p.timeUnitsModel->getLabel(shown.end_time_inclusive())).
                        arg(!frames ? "No markers" :
                            1 == markerFrames.size() ? "1 marker" :
                            ftk::Format("{0} markers").arg(markerFrames.size()).str());
                }
                if (error.empty() && !frames)
                {
                    fileText = "-";
                }
                else if (error.empty())
                {
                    // The first file and the last, a line each, so that
                    // each is elided on its own if the tool is narrow.
                    fileText = getExportFileName(options, models::ExportFileType::Seq, first);
                    if (last != first)
                    {
                        fileText += "\n" +
                            getExportFileName(options, models::ExportFileType::Seq, last);
                    }
                }
            }
            p.fileLabel->setText(fileText);
            p.fileLabel->setTooltip(fileText);
            p.fileLabel->setTextRole(error.empty() ?
                ftk::ColorRole::Text :
                ftk::ColorRole::Red);
            p.rangeLabel->setText(rangeText);
            // The button says which of the two it is about to do.
            p.exportButton->setText(markers ? "Export Marker Frames" : "Export Sequence");
            p.exportButton->setEnabled(p.player && error.empty() && frames);
        }

        struct MovieExportWidget::Private
        {
            std::shared_ptr<tl::Player> player;
            std::shared_ptr<models::SettingsModel> settings;
            std::shared_ptr<models::TimeUnitsModel> timeUnitsModel;
            std::vector<std::string> exts;
            std::vector<std::string> presetExts;
            std::vector<std::string> audioCodecs;
            std::vector<std::string> presets;

            std::shared_ptr<ftk::LineEdit> fileNameEdit;
            std::shared_ptr<ftk::ComboBox> extComboBox;
            std::shared_ptr<ftk::ComboBox> audioCodecComboBox;
            std::shared_ptr<ftk::ComboBox> presetComboBox;
            std::shared_ptr<ftk::Label> audioNoteLabel;
            std::shared_ptr<ftk::Label> fileLabel;
            std::shared_ptr<ftk::Label> rangeLabel;
            std::shared_ptr<ftk::PushButton> exportButton;
            std::shared_ptr<ftk::FormLayout> formLayout;
            std::shared_ptr<ftk::VerticalLayout> layout;

#if defined(TLRENDER_FFMPEG_PLUGIN)
            std::shared_ptr<ftk::Observer<tl::ffmpeg_cmd::Options> > cmdObserver;
#endif // TLRENDER_FFMPEG_PLUGIN
            std::shared_ptr<ftk::Observer<models::ExportSettings> > settingsObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::TimeRange> > inOutRangeObserver;
            std::shared_ptr<ftk::Observer<tl::TimeUnits> > timeUnitsObserver;
        };

        void MovieExportWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<models::TimeUnitsModel>& timeUnitsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            IExportWidget::_init(context, "djv::app::MovieExportWidget", parent);
            FTK_P();

            p.settings = settingsModel;
            p.timeUnitsModel = timeUnitsModel;

            p.exts = getMovieExts(context);
#if defined(TLRENDER_FFMPEG_PLUGIN)
            auto ioSystem = context->getSystem<tl::WriteSystem>();
            auto ffmpegPlugin = ioSystem->getPlugin<tl::ffmpeg::WritePlugin>();
            p.audioCodecs.push_back("Auto");
            for (const auto& codec : ffmpegPlugin->getAudioCodecs())
            {
                if (std::find(movieAudioCodecs.begin(), movieAudioCodecs.end(), codec) != movieAudioCodecs.end())
                {
                    p.audioCodecs.push_back(codec);
                }
            }
#endif // TLRENDER_FFMPEG_PLUGIN

            p.fileNameEdit = ftk::LineEdit::create(context);
            p.fileNameEdit->setHStretch(ftk::Stretch::Expanding);
            p.fileNameEdit->setTooltip(getFileNameTooltip(
                models::ExportFileType::Movie));
            ftk::setScreenshotTag(p.fileNameEdit, "Export.MovieFileName");
            p.presetExts = p.exts;
            p.extComboBox = ftk::ComboBox::create(context, p.presetExts);
            p.extComboBox->setHStretch(ftk::Stretch::Expanding);
            p.extComboBox->setTooltip(
                tooltip("Export/MovieFileType"));
            ftk::setScreenshotTag(p.extComboBox, "Export.MovieExt");
            p.audioCodecComboBox = ftk::ComboBox::create(context, p.audioCodecs);
            p.audioCodecComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.audioCodecComboBox, "Export.MovieAudioCodec");
            // Filled from the presets that can be written (_presetsUpdate()).
            p.presetComboBox = ftk::ComboBox::create(context);
            p.presetComboBox->setHStretch(ftk::Stretch::Expanding);
            p.presetComboBox->setTooltip(
                tooltip("Export/MoviePreset"));
            ftk::setScreenshotTag(p.presetComboBox, "Export.MoviePreset");

            p.audioNoteLabel = ftk::Label::create(context);
            // Elided like the output name above: a sentence of its own would
            // otherwise set how wide the tools panel has to be. The whole of
            // it is in the tooltip.
            p.audioNoteLabel->setElide(true, ftk::ElideMode::Right);
            p.audioNoteLabel->setHStretch(ftk::Stretch::Expanding);

            p.fileLabel = ftk::Label::create(context);
            // A long name, or the two a sequence shows, would otherwise widen
            // the whole tools panel. The full text is in the tooltip.
            p.fileLabel->setElide(true, ftk::ElideMode::Middle);
            p.fileLabel->setHStretch(ftk::Stretch::Expanding);
            p.rangeLabel = ftk::Label::create(context);

            p.exportButton = ftk::PushButton::create(context, "Export Movie");
            ftk::setScreenshotTag(p.exportButton, "Export.MovieExport");
            p.exportButton->setTooltip(
                tooltip("Export/MovieExport"));

            p.layout = ftk::VerticalLayout::create(context);

            _setWidget(p.layout);
            // No margin: the rows go on from the export widget's own, as
            // one form.
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout = ftk::FormLayout::create(context, p.layout);
            auto formLayout = p.formLayout;
            formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            // The preset before the file type it is written to, since it
            // decides which types are offered and can change the one that
            // is chosen.
            formLayout->addRow("File name:", p.fileNameEdit);
            formLayout->addRow("Preset:", p.presetComboBox);
            formLayout->addRow("Extension:", p.extComboBox);
            formLayout->addRow("Audio codec:", p.audioCodecComboBox);
            // What the export will do with the audio, written where the
            // export is set up rather than left to the tooltip of a control
            // that is greyed out (DJV #885).
            ftk::setScreenshotTag(p.audioNoteLabel, "Export.MovieAudioNote");
            formLayout->addRow("", p.audioNoteLabel);
            ftk::setScreenshotTag(p.fileLabel, "Export.MovieFile");
            formLayout->addRow("Output:", p.fileLabel);
            ftk::setScreenshotTag(p.rangeLabel, "Export.MovieRange");
            formLayout->addRow("Range:", p.rangeLabel);
            p.layout->addSpacer(ftk::SizeRole::Spacing);
            p.exportButton->setParent(p.layout);
            // The frame cache is not the whole of the memory: an encoder
            // holds frames of its own, gigabytes for a long GOP codec at 4K,
            // which a cache set for playback does not leave room for (DJV
            // #947).
            auto memoryLabel = ftk::Label::create(
                context,
                "Exports use additional memory, up to a few GB.",
                p.layout);
            memoryLabel->setWrap(36);
            memoryLabel->setWrapToFit(true);
            memoryLabel->setTextRole(ftk::ColorRole::TextDisabled);
            ftk::setScreenshotTag(memoryLabel, "Export.MovieMemoryNote");

            // The command line presets follow the ffmpeg application the
            // settings name. Before the export settings, which are checked
            // against the presets.
#if defined(TLRENDER_FFMPEG_PLUGIN)
            p.cmdObserver = ftk::Observer<tl::ffmpeg_cmd::Options>::create(
                p.settings->observeFFmpegCmd(),
                [this](const tl::ffmpeg_cmd::Options&)
                {
                    _presetsUpdate();
                });
#else // TLRENDER_FFMPEG_PLUGIN
            _presetsUpdate();
#endif // TLRENDER_FFMPEG_PLUGIN

            p.settingsObserver = ftk::Observer<models::ExportSettings>::create(
                p.settings->observeExport(),
                [this](const models::ExportSettings& value)
                {
                    FTK_P();
                    auto options = value;
                    if (models::splitExt(options.movieFileName, options.movieExt, p.exts))
                    {
                        p.settings->setExport(options);
                        return;
                    }
                    if (!p.presets.empty() &&
                        std::find(p.presets.begin(), p.presets.end(), options.moviePreset) ==
                            p.presets.end())
                    {
                        // Saved by a build that could write it, or by an
                        // older version; the combo box would otherwise show
                        // nothing selected and the export would fall back
                        // without saying so.
                        options.moviePreset = p.presets.front();
                        p.settings->setExport(options);
                        return;
                    }
                    if (p.fileNameEdit->getText() != value.movieFileName)
                    {
                        p.fileNameEdit->setText(value.movieFileName);
                    }
                    _extsUpdate();
                    auto i = std::find(p.audioCodecs.begin(), p.audioCodecs.end(), value.movieAudioCodec);
                    p.audioCodecComboBox->setCurrentIndex(i != p.audioCodecs.end() ? (i - p.audioCodecs.begin()) : -1);
                    i = std::find(p.presets.begin(), p.presets.end(), value.moviePreset);
                    p.presetComboBox->setCurrentIndex(i != p.presets.end() ? (i - p.presets.begin()) : -1);
                    _audioUpdate();
                    _infoUpdate();
                });

            p.timeUnitsObserver = ftk::Observer<tl::TimeUnits>::create(
                p.timeUnitsModel->observeTimeUnits(),
                [this](tl::TimeUnits)
                {
                    _infoUpdate();
                });

            p.fileNameEdit->setCallback(
                [this](const std::string& value)
                {
                    FTK_P();
                    auto options = p.settings->getExport();
                    options.movieFileName = value;
                    models::splitExt(options.movieFileName, options.movieExt, p.exts);
                    p.settings->setExport(options);
                    if (p.fileNameEdit->getText() != options.movieFileName)
                    {
                        p.fileNameEdit->setText(options.movieFileName);
                    }
                });

            p.extComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.presetExts.size()))
                    {
                        auto options = p.settings->getExport();
                        options.movieExt = p.presetExts[value];
                        p.settings->setExport(options);
                    }
                });

            p.fileNameEdit->setTextChangedCallback(
                [this](const std::string&)
                {
                    _infoUpdate();
                });

            p.audioCodecComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.audioCodecs.size()))
                    {
                        auto options = p.settings->getExport();
                        options.movieAudioCodec = p.audioCodecs[value];
                        p.settings->setExport(options);
                    }
                });

            p.presetComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.presets.size()))
                    {
                        auto options = p.settings->getExport();
                        options.moviePreset = p.presets[value];
                        p.settings->setExport(options);
                    }
                });

        }

        MovieExportWidget::MovieExportWidget() :
            _p(new Private)
        {}

        MovieExportWidget::~MovieExportWidget()
        {}

        std::shared_ptr<MovieExportWidget> MovieExportWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<models::TimeUnitsModel>& timeUnitsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<MovieExportWidget>(new MovieExportWidget);
            out->_init(context, settingsModel, timeUnitsModel, parent);
            return out;
        }

        void MovieExportWidget::_extsUpdate()
        {
            FTK_P();
            // Only the containers the preset is written to: every other
            // pairing is one the export would have to refuse, and some of
            // them only when it reached the end (DJV #886).
            std::vector<std::string> exts = p.exts;
#if defined(TLRENDER_FFMPEG_PLUGIN)
            const std::string presetName = p.settings->getExport().moviePreset;
            for (const auto& preset : tl::ffmpeg::getWritePresets())
            {
                if (preset.name == presetName && !preset.exts.empty())
                {
                    exts.clear();
                    for (const auto& ext : preset.exts)
                    {
                        // What this build writes, of what the preset names.
                        if (std::find(p.exts.begin(), p.exts.end(), ext) != p.exts.end())
                        {
                            exts.push_back(ext);
                        }
                    }
                    break;
                }
            }
#endif // TLRENDER_FFMPEG_PLUGIN
            if (exts.empty())
            {
                exts = p.exts;
            }
            if (exts != p.presetExts)
            {
                p.presetExts = exts;
                p.extComboBox->setItems(p.presetExts);
            }

            // The extension the preset was left with may not be one of
            // these; it is moved to the first, which is what the preset is
            // written to unless another is chosen.
            auto options = p.settings->getExport();
            const auto i = std::find(
                p.presetExts.begin(), p.presetExts.end(), options.movieExt);
            if (i == p.presetExts.end() && !p.presetExts.empty())
            {
                options.movieExt = p.presetExts.front();
                p.settings->setExport(options);
            }
            else
            {
                p.extComboBox->setCurrentIndex(
                    i != p.presetExts.end() ?
                        static_cast<int>(i - p.presetExts.begin()) :
                        -1);
            }
        }

        void MovieExportWidget::_presetsUpdate()
        {
            FTK_P();
            // The presets are the whole surface, so choosing an output does
            // not mean picking through every encoder FFmpeg has; what they
            // cannot express is what tlbake is for. Only the ones that can be
            // written: a minimal FFmpeg has no ProRes encoder, nor does a
            // build that leaves it out, an ffmpeg application may have no
            // H.264 encoder or not be there at all, and offering one would
            // only fail when the export starts.
            p.presets.clear();
#if defined(TLRENDER_FFMPEG_PLUGIN)
            if (auto context = getContext())
            {
                auto ffmpegPlugin = context->getSystem<tl::WriteSystem>()->
                    getPlugin<tl::ffmpeg::WritePlugin>();
                for (const auto& preset : ffmpegPlugin->getWritePresets(p.settings->getIOOptions()))
                {
                    p.presets.push_back(preset.name);
                }
            }
#endif // TLRENDER_FFMPEG_PLUGIN
            p.presetComboBox->setItems(p.presets);
            auto options = p.settings->getExport();
            const auto i = std::find(p.presets.begin(), p.presets.end(), options.moviePreset);
            if (i == p.presets.end() && !p.presets.empty())
            {
                // The settings observer shows it.
                options.moviePreset = p.presets.front();
                p.settings->setExport(options);
            }
            else
            {
                p.presetComboBox->setCurrentIndex(i != p.presets.end() ? (i - p.presets.begin()) : -1);
            }
        }

        void MovieExportWidget::_audioUpdate()
        {
            FTK_P();
            // The audio codec has something to say only when the file has
            // audio and the preset is not a command line one, which writes
            // video only.
            bool presetCmd = false;
            // Or one whose format has nowhere to put audio: a GIF.
            bool presetSilent = false;
#if defined(TLRENDER_FFMPEG_PLUGIN)
            const std::string presetName = p.settings->getExport().moviePreset;
            for (const auto& preset : tl::ffmpeg::getWritePresets())
            {
                if (preset.name == presetName)
                {
                    presetCmd = preset.command;
                    presetSilent = !preset.audio;
                    break;
                }
            }
#endif // TLRENDER_FFMPEG_PLUGIN
            const bool presetNoAudio = presetCmd || presetSilent;
            const bool hasAudio =
                !p.player || p.player->getIOInfo().audio.isValid();
            p.audioCodecComboBox->setEnabled(hasAudio && !presetNoAudio);
            // Why it is disabled, where it is: a preset that writes no audio
            // reads as a setting that does not apply, and a file that has no
            // audio reads the same way (DJV #885).
            p.audioCodecComboBox->setTooltip(
                presetSilent ?
                tooltip("Export/AudioCodecSilent") :
                presetCmd ?
                tooltip("Export/AudioCodecCommandLine") :
                (hasAudio ?
                    tooltip("Export/AudioCodec") :
                    tooltip("Export/AudioCodecNoAudio")));

            // Said in the tool rather than only in the tooltip of the
            // control that is greyed out: audio that the file has and the
            // export will not write is the case worth seeing without
            // hovering anything, so it is the one in red.
            std::string note;
            if (presetNoAudio)
            {
                note = "This preset does not support audio export.";
            }
            else if (!hasAudio)
            {
                note = "The file has no audio.";
            }
            p.audioNoteLabel->setText(note);
            p.audioNoteLabel->setTextRole(presetNoAudio && hasAudio ?
                ftk::ColorRole::Red :
                ftk::ColorRole::TextDisabled);
            p.formLayout->setRowVisible(p.audioNoteLabel, !note.empty());
        }

        void MovieExportWidget::setPlayer(const std::shared_ptr<tl::Player>& value)
        {
                FTK_P();
                p.player = value;
                _infoUpdate();
                _audioUpdate();
                if (value)
                {
                    p.inOutRangeObserver = ftk::Observer<OTIO_NS::TimeRange>::create(
                        value->observeInOutRange(),
                        [this](const OTIO_NS::TimeRange&)
                        {
                            _infoUpdate();
                        });
                }
                else
                {
                    p.inOutRangeObserver.reset();
                    _infoUpdate();
                }
        }

        void MovieExportWidget::setExportCallback(const std::function<void(void)>& value)
        {
            _p->exportButton->setClickedCallback(value);
        }

        void MovieExportWidget::_infoUpdate()
        {
            FTK_P();
            // From the text being typed rather than the setting, which only
            // changes once the edit is committed, so that what is wrong with
            // a name shows while it is being typed.
            auto options = p.settings->getExport();
            options.movieFileName = p.fileNameEdit->getText();
            models::splitExt(options.movieFileName, options.movieExt, p.exts);
            const std::string error = models::getFileNameError(
                options.movieFileName,
                options.movieExt,
                models::ExportFileType::Movie,
                p.exts);
            std::string fileText = error.empty() ? "-" : error;
            std::string rangeText = "-";
            if (p.player)
            {
                const OTIO_NS::TimeRange range = p.player->getInOutRange();
                if (error.empty())
                {
                    fileText = getExportFileName(
                        options,
                        models::ExportFileType::Movie,
                        static_cast<int64_t>(range.start_time().value()));
                }
                rangeText = getRangeText(range, p.timeUnitsModel);
            }
            p.fileLabel->setText(fileText);
            p.fileLabel->setTooltip(fileText);
            p.fileLabel->setTextRole(error.empty() ?
                ftk::ColorRole::Text :
                ftk::ColorRole::Red);
            p.rangeLabel->setText(rangeText);
            p.exportButton->setEnabled(p.player && error.empty());
        }
    }
}
