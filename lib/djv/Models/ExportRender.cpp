// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/ExportRender.h>

#include <djv/Models/AnnotationsModel.h>
#include <djv/Models/ColorModel.h>
#include <djv/Models/FilesModel.h>
#include <djv/Models/StrokeDraw.h>
#include <djv/Models/ViewportModel.h>

#include <tlRender/UI/OffscreenRender.h>
#include <tlRender/UI/Viewport.h>
#include <tlRender/Timeline/IRender.h>
#include <tlRender/Timeline/Player.h>
#include <tlRender/IO/System.h>

#include <ftk/Core/Context.h>
#include <ftk/Core/FontSystem.h>
#include <ftk/Core/Format.h>

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace djv
{
    namespace models
    {
        std::vector<ftk::ImageInfo> getExportInfos(
            const std::shared_ptr<tl::Player>& player,
            const std::optional<tl::VideoFrame>& storedFrame)
        {
            std::vector<ftk::ImageInfo> out;
            if (player)
            {
                const tl::IOInfo& ioInfo = player->getIOInfo();
                if (!ioInfo.video.empty() && storedFrame.has_value())
                {
                    out.push_back(ioInfo.video.front());
                    out.push_back(
                        !storedFrame->layers.empty() && storedFrame->layers.front().image ?
                        storedFrame->layers.front().image->getInfo() :
                        ftk::ImageInfo());
                }
                else if (!ioInfo.video.empty())
                {
                    out.push_back(ioInfo.video.front());
                    for (const auto& compare : player->getCompare())
                    {
                        const tl::IOInfo& compareIOInfo = compare->getIOInfo();
                        out.push_back(
                            !compareIOInfo.video.empty() ?
                            compareIOInfo.video.front() :
                            ftk::ImageInfo());
                    }
                }
            }
            return out;
        }

        ftk::Size2I getExportDefaultSize(
            const tl::CompareOptions& compareOptions,
            const tl::AspectRatioOptions& aspectRatio,
            const std::vector<ftk::ImageInfo>& infos)
        {
            ftk::Size2I out = tl::getRenderSize(compareOptions, aspectRatio, infos);
            if (!out.isValid() && !infos.empty())
            {
                out = tl::getRenderSize(infos.front(), aspectRatio);
            }
            return out;
        }

        std::vector<ftk::Box2I> scaleBoxes(
            const std::vector<ftk::Box2I>& boxes,
            const ftk::Size2I& from,
            const ftk::Size2I& to)
        {
            if (!from.isValid() || from == to)
            {
                return boxes;
            }
            const double sx = to.w / static_cast<double>(from.w);
            const double sy = to.h / static_cast<double>(from.h);
            std::vector<ftk::Box2I> out;
            for (const auto& box : boxes)
            {
                const int x0 = std::lround(box.min.x * sx);
                const int y0 = std::lround(box.min.y * sy);
                const int x1 = std::lround((box.max.x + 1) * sx);
                const int y1 = std::lround((box.max.y + 1) * sy);
                out.push_back(ftk::Box2I(x0, y0, x1 - x0, y1 - y0));
            }
            return out;
        }

        ExportRenderOptions getExportRenderOptions(
            const std::shared_ptr<tl::Player>& player,
            const std::shared_ptr<ViewportModel>& viewportModel,
            const std::shared_ptr<ColorModel>& colorModel,
            const std::shared_ptr<FilesModel>& filesModel,
            const std::shared_ptr<AnnotationsModel>& annotationsModel,
            const std::vector<std::string>& sourceIds,
            const ftk::Size2I& size,
            ftk::ImageType type,
            bool burnAnnotations)
        {
            ExportRenderOptions out;
            out.info.size = size;
            out.info.type = type;
            out.colorBuffer = tl::ui::getViewportColorBufferDefault();

            // The sources and their layout, at the size asked for.
            const auto& displayOptions = viewportModel->getDisplayOptions();
            out.compareOptions = filesModel->getCompareOptions();
            out.storedFrame = filesModel->getCompareFrameStore();
            const std::vector<ftk::ImageInfo> infos = getExportInfos(player, out.storedFrame);
            out.boxes = scaleBoxes(
                tl::getBoxes(out.compareOptions, displayOptions.aspectRatio, infos),
                getExportDefaultSize(out.compareOptions, displayOptions.aspectRatio, infos),
                size);

            // The color as the viewport shows it: each file's resolved input
            // color space, and the same per layer resolution.
            out.ocioOptions = colorModel->getOCIOOptions();
            out.lutOptions = colorModel->getLUTOptions();
            out.imageOptions = std::vector<ftk::ImageOptions>(
                infos.size(),
                viewportModel->getImageOptions());
            out.displayOptions = std::vector<tl::DisplayOptions>(
                infos.size(),
                displayOptions);
            const auto resolvedInputs = colorModel->observeResolvedInputs()->get();
            for (size_t i = 0; i < out.displayOptions.size() && i < resolvedInputs.size(); ++i)
            {
                out.displayOptions[i].ocioInput = resolvedInputs[i];
            }
            std::weak_ptr<ColorModel> colorModelWeak = colorModel;
            out.ocioInputResolver =
                [colorModelWeak](const std::string& path, const ftk::ImageTags& tags)
                {
                    std::string out;
                    if (auto colorModel = colorModelWeak.lock())
                    {
                        if (colorModel->getOCIOOptions().input.empty())
                        {
                            out = colorModel->resolveInput(path, tags);
                        }
                    }
                    return out;
                };

            // The drawings.
            out.burnAnnotations = burnAnnotations;
            if (burnAnnotations)
            {
                if (annotationsModel)
                {
                    out.annotations = annotationsModel->getAnnotations();
                }
                out.sourceIds = sourceIds;
                // A stored frame takes no drawings, as in the viewport.
                if (out.storedFrame.has_value() && out.sourceIds.size() > 1)
                {
                    out.sourceIds.resize(1);
                }
                out.infos = infos;
            }
            return out;
        }

        std::string getStillFileName(
            const ftk::Path& source,
            const std::string& time,
            const std::string& ext)
        {
            // A sequence's name without its frame number and what separates
            // it, or a file's name without its extension. Only a sequence
            // loses its number: a movie or a single image whose name ends
            // in digits, as a camera's IMG_1589.MOV does, keeps them.
            std::string name = source.getBase();
            if (source.isSeq())
            {
                while (!name.empty() && ('.' == name.back() || '_' == name.back() || '-' == name.back()))
                {
                    name.pop_back();
                }
            }
            else
            {
                name += source.getNum();
            }
            if (name.empty())
            {
                name = "still";
            }
            std::string label = time;
            for (auto& c : label)
            {
                switch (c)
                {
                case ':':
                case ';':
                case '/':
                case '\\':
                case '*':
                case '?':
                case '"':
                case '<':
                case '>':
                case '|':
                case ' ':
                    c = '-';
                    break;
                default: break;
                }
            }
            return label.empty() ? name + ext : name + "_" + label + ext;
        }

        std::string getExportTimeLeft(
            int64_t framesDone,
            int64_t framesTotal,
            double secondsElapsed)
        {
            std::string out;
            if (framesDone >= 3 && secondsElapsed >= 1.0 && framesTotal > framesDone)
            {
                const double left =
                    secondsElapsed / framesDone * (framesTotal - framesDone);
                if (left < 10.0)
                {
                    out = "a few seconds left";
                }
                else if (left < 60.0)
                {
                    // To the nearest five, so it does not flicker.
                    const int seconds = static_cast<int>(std::round(left / 5.0) * 5.0);
                    out = ftk::Format("about {0} seconds left").arg(seconds);
                }
                else if (left < 3600.0)
                {
                    const int minutes = static_cast<int>(std::round(left / 60.0));
                    out = 1 == minutes ?
                        std::string("about a minute left") :
                        ftk::Format("about {0} minutes left").arg(minutes).str();
                }
                else
                {
                    const int hours = static_cast<int>(left / 3600.0);
                    const int minutes = static_cast<int>(std::round((left - hours * 3600.0) / 60.0));
                    out = ftk::Format("about {0} h {1} min left").arg(hours).arg(minutes);
                }
            }
            return out;
        }

        std::string getExportElapsed(double seconds)
        {
            std::string out;
            // Under a minute to a tenth of a second: what rounds up to a
            // minute is shown as one.
            const double tenths = std::round(std::max(seconds, 0.0) * 10.0) / 10.0;
            if (tenths < 60.0)
            {
                out = ftk::Format("{0} s").arg(tenths, 1).str();
            }
            else
            {
                const int64_t whole = static_cast<int64_t>(std::round(seconds));
                const int h = static_cast<int>(whole / 3600);
                const int m = static_cast<int>((whole % 3600) / 60);
                const int s = static_cast<int>(whole % 60);
                out = h > 0 ?
                    ftk::Format("{0} h {1} min {2} s").
                        arg(h).arg(m, 2, '0').arg(s, 2, '0').str() :
                    ftk::Format("{0} min {1} s").arg(m).arg(s, 2, '0').str();
            }
            return out;
        }

        std::string getStillTimeLabel(
            const OTIO_NS::RationalTime& time,
            const OTIO_NS::TimeRange& range,
            tl::TimeUnits units,
            const std::string& timecodeLabel)
        {
            // How many digits the largest whole number in the range has.
            const auto digits = [](int64_t value)
            {
                int out = 1;
                for (value = std::abs(value); value >= 10; value /= 10)
                {
                    ++out;
                }
                return out;
            };
            std::string out;
            switch (units)
            {
            case tl::TimeUnits::Frames:
            {
                const int64_t frame = static_cast<int64_t>(time.to_frames());
                const int width = digits(static_cast<int64_t>(
                    range.end_time_inclusive().to_frames()));
                std::stringstream ss;
                if (frame < 0)
                {
                    ss << "-";
                }
                ss << std::setfill('0') << std::setw(width) << std::abs(frame);
                out = ss.str();
                break;
            }
            case tl::TimeUnits::Seconds:
            {
                const double seconds = time.to_seconds();
                const int width = digits(static_cast<int64_t>(
                    std::floor(range.end_time_inclusive().to_seconds())));
                std::stringstream ss;
                if (seconds < 0.0)
                {
                    ss << "-";
                }
                // The whole seconds padded, the point, two decimals.
                ss << std::fixed << std::setprecision(2) << std::setfill('0') <<
                    std::setw(width + 3) << std::abs(seconds) << "s";
                out = ss.str();
                break;
            }
            default:
                out = timecodeLabel;
                break;
            }
            return out;
        }

        void writeStill(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<tl::Player>& player,
            const std::shared_ptr<ViewportModel>& viewportModel,
            const std::shared_ptr<ColorModel>& colorModel,
            const std::shared_ptr<FilesModel>& filesModel,
            const std::shared_ptr<AnnotationsModel>& annotationsModel,
            const std::vector<std::string>& sourceIds,
            bool burnAnnotations,
            const ftk::Path& path)
        {
            if (!player)
            {
                throw std::runtime_error("No file to write a still of");
            }
            const tl::IOInfo& ioInfo = player->getIOInfo();
            if (ioInfo.video.empty())
            {
                throw std::runtime_error("No video to render");
            }
            auto plugin = context->getSystem<tl::WriteSystem>()->getPlugin(path);
            if (!plugin)
            {
                throw std::runtime_error(
                    ftk::Format("Cannot write: \"{0}\"").arg(path.get()));
            }

            // The size the sources are shown at together, and the type the
            // writer takes nearest the source's.
            ftk::ImageInfo info;
            info.size = getExportDefaultSize(
                filesModel->getCompareOptions(),
                viewportModel->getDisplayOptions().aspectRatio,
                getExportInfos(player, filesModel->getCompareFrameStore()));
            info.type = ioInfo.video.front().type;
            info = plugin->getInfo(info);
            if (ftk::ImageType::None == info.type)
            {
                info.type = ftk::ImageType::RGBA_U8;
            }

            // What the pixels are: the display's description when color
            // managed, which is what is baked in, otherwise the source's.
            const OTIO_NS::RationalTime time = player->getCurrentTime();
            tl::IOInfo outputInfo;
            outputInfo.video.push_back(info);
            outputInfo.videoTime = OTIO_NS::TimeRange(time, OTIO_NS::RationalTime(1.0, time.rate()));
            const tl::OCIOOptions& ocioOptions = colorModel->getOCIOOptions();
            if (ocioOptions.enabled && !ocioOptions.display.empty() && !ocioOptions.view.empty())
            {
                const ftk::ImageTags colorTags = tl::getDisplayColorTags(ocioOptions, true);
                outputInfo.tags.insert(colorTags.begin(), colorTags.end());
            }
            else
            {
                for (const auto& tag : { "Color Primaries", "Color Transfer", "Chromaticities" })
                {
                    const auto i = ioInfo.tags.find(tag);
                    if (i != ioInfo.tags.end())
                    {
                        outputInfo.tags[tag] = i->second;
                    }
                }
            }

            auto render = ExportRender::create(
                context,
                getExportRenderOptions(
                    player,
                    viewportModel,
                    colorModel,
                    filesModel,
                    annotationsModel,
                    sourceIds,
                    info.size,
                    info.type,
                    burnAnnotations));
            // The file is written with the name given. A name that ends in
            // a number, as one ending in the time does, would otherwise be
            // taken for a frame of a sequence, and the number replaced with
            // the frame's.
            ftk::PathOptions pathOptions;
            pathOptions.seqMaxDigits = 0;
            const ftk::Path writePath(path.get(), pathOptions);
            auto writer = plugin->write(writePath, outputInfo, tl::IOOptions());
            writer->writeVideo(time, render->render(player, time));
            writer->finish();
        }

        ExportSources getExportSources(const std::shared_ptr<tl::Player>& player)
        {
            ExportSources out;
            if (player)
            {
                out.timeline = player->getTimeline();
                out.videoLayer = player->getVideoLayer();
                out.compare = player->getCompare();
                out.compareVideoLayers = player->getCompareVideoLayers();
                out.timeRange = player->getTimeRange();
                out.compareTime = player->getCompareTime();
                out.speed = player->getSpeed();
            }
            return out;
        }

        namespace
        {
            std::shared_ptr<tl::Timeline> reopen(
                const std::shared_ptr<ftk::Context>& context,
                const std::shared_ptr<tl::Timeline>& timeline)
            {
                std::shared_ptr<tl::Timeline> out;
                if (timeline)
                {
                    out = tl::Timeline::create(
                        context,
                        timeline->getPath(),
                        timeline->getAudioPath(),
                        timeline->getOptions());
                    out->setMediaReferenceKey(timeline->getMediaReferenceKey());
                }
                return out;
            }
        }

        ExportSources openExportSources(
            const std::shared_ptr<ftk::Context>& context,
            const ExportSources& sources)
        {
            ExportSources out = sources;
            out.timeline = reopen(context, sources.timeline);
            for (size_t i = 0; i < out.compare.size(); ++i)
            {
                out.compare[i] = reopen(context, sources.compare[i]);
            }
            return out;
        }

        tl::IOOptions getExportIOOptions(
            const tl::IOOptions& timelineOptions,
            int videoLayer)
        {
            tl::IOOptions out = timelineOptions;
            out["Layer"] = ftk::Format("{0}").arg(videoLayer);
            out["SeqIO/LineStep"] = "1";
            return out;
        }

        bool ExportFrameRequest::isReady() const
        {
            for (const auto& request : requests)
            {
                if (request.future.valid() &&
                    request.future.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
                {
                    return false;
                }
            }
            return true;
        }

        struct ExportRender::Private
        {
            std::weak_ptr<ftk::Context> context;
            ExportRenderOptions options;
            std::shared_ptr<tl::ui::OffscreenRender> offscreen;
            std::shared_ptr<tl::IRender> render;
        };

        void ExportRender::_init(
            const std::shared_ptr<ftk::Context>& context,
            const ExportRenderOptions& options)
        {
            FTK_P();
            p.context = context;
            p.options = options;
            if (ftk::ImageType::None == p.options.colorBuffer)
            {
                p.options.colorBuffer = tl::ui::getViewportColorBufferDefault();
            }
            if (!tl::ui::OffscreenRender::canRead(p.options.info.type))
            {
                throw std::runtime_error(
                    ftk::Format("Cannot render images of the type: {0}").
                    arg(p.options.info.type));
            }
            p.offscreen = tl::ui::OffscreenRender::create(
                context,
                p.options.info.size,
                p.options.colorBuffer);
            p.render = p.offscreen->getRender();
            p.render->setOCIOInputResolver(p.options.ocioInputResolver);
        }

        ExportRender::ExportRender() :
            _p(new Private)
        {}

        ExportRender::~ExportRender()
        {}

        std::shared_ptr<ExportRender> ExportRender::create(
            const std::shared_ptr<ftk::Context>& context,
            const ExportRenderOptions& options)
        {
            auto out = std::shared_ptr<ExportRender>(new ExportRender);
            out->_init(context, options);
            return out;
        }

        ExportFrameRequest ExportRender::request(
            const ExportSources& sources,
            const OTIO_NS::RationalTime& t)
        {
            FTK_P();
            ExportFrameRequest out;
            out.time = t;
            if (!sources.timeline)
            {
                return out;
            }

            // The video for the A file and each of the files it is being
            // compared with. The requests are all made before any of them
            // is waited on so that the sources are read in parallel.
            auto ioOptions = getExportIOOptions(
                sources.timeline->getOptions().ioOptions,
                sources.videoLayer);
            out.requests.push_back(sources.timeline->getVideo(t, ioOptions));
            out.times.push_back(t);
            // A stored frame needs nothing read for the compared files.
            if (!p.options.storedFrame.has_value())
            {
                for (size_t i = 0; i < sources.compare.size(); ++i)
                {
                    // The same time mapping the player uses, so that the
                    // frame rendered for each source is the frame that was
                    // on screen.
                    const OTIO_NS::RationalTime compareTime = tl::getCompareTime(
                        t,
                        sources.timeRange,
                        sources.compare[i]->getTimeRange(),
                        sources.compareTime);
                    out.times.push_back(compareTime);
                    ioOptions["Layer"] = ftk::Format("{0}").arg(
                        i < sources.compareVideoLayers.size() ?
                        sources.compareVideoLayers[i] :
                        sources.videoLayer);
                    out.requests.push_back(sources.compare[i]->getVideo(compareTime, ioOptions));
                }
            }
            return out;
        }

        std::shared_ptr<ftk::Image> ExportRender::render(
            const std::shared_ptr<tl::Player>& player,
            const OTIO_NS::RationalTime& t)
        {
            auto request = this->request(getExportSources(player), t);
            return render(request);
        }

        std::shared_ptr<ftk::Image> ExportRender::render(ExportFrameRequest& request)
        {
            FTK_P();
            std::vector<tl::VideoFrame> videoFrame;
            for (auto& i : request.requests)
            {
                videoFrame.push_back(i.future.valid() ? i.future.get() : tl::VideoFrame());
            }
            request.requests.clear();
            videoFrame = tl::withHeldFrame(videoFrame, p.options.storedFrame);
            const std::vector<OTIO_NS::RationalTime>& times = request.times;

            // Render the video, and the drawings over it.
            p.offscreen->begin();
            p.render->setOCIOOptions(p.options.ocioOptions);
            p.render->setLUTOptions(p.options.lutOptions);
            p.render->drawVideo(
                videoFrame,
                p.options.boxes,
                p.options.imageOptions,
                p.options.displayOptions,
                p.options.compareOptions,
                p.options.colorBuffer);
            if (p.options.burnAnnotations)
            {
                if (auto context = p.context.lock())
                {
                    auto fontSystem = context->getSystem<ftk::FontSystem>();
                    for (const auto& annotation : p.options.annotations)
                    {
                        // The source's place in the layout, and the frame it
                        // is showing at this time.
                        int index = -1;
                        for (size_t i = 0; i < p.options.sourceIds.size(); ++i)
                        {
                            if (p.options.sourceIds[i] == annotation.sourceId)
                            {
                                index = static_cast<int>(i);
                                break;
                            }
                        }
                        if (index < 0 ||
                            index >= static_cast<int>(p.options.boxes.size()) ||
                            index >= static_cast<int>(p.options.infos.size()) ||
                            index >= static_cast<int>(times.size()))
                        {
                            continue;
                        }
                        if (!sameTime(annotation.time, times[index]))
                        {
                            continue;
                        }
                        const ftk::Box2I& box = p.options.boxes[index];
                        const ftk::Size2I& imageSize = p.options.infos[index].size;
                        if (!imageSize.isValid())
                        {
                            continue;
                        }
                        // Down as well as across: the box is stretched one
                        // way more than the other where the image has a
                        // pixel aspect, or an aspect ratio is set.
                        const float scale = box.w() / static_cast<float>(imageSize.w);
                        const float scaleY = box.h() / static_cast<float>(imageSize.h);
                        for (const auto& stroke : annotation.strokes)
                        {
                            drawStroke(
                                p.render,
                                fontSystem,
                                stroke,
                                [&box, scale, scaleY](const ftk::V2F& point)
                                {
                                    return ftk::V2F(
                                        box.min.x + point.x * scale,
                                        box.min.y + point.y * scaleY);
                                },
                                scale);
                        }
                    }
                }
            }
            p.offscreen->end();
            return p.offscreen->read(p.options.info);
        }
    }
}
