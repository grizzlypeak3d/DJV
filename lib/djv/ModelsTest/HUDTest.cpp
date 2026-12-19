// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/HUDTest.h>

#include <djv/Models/HUD.h>

#include <ftk/Core/Assert.h>

namespace djv
{
    namespace models_tests
    {
        HUDTest::HUDTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::HUDTest")
        {}

        std::shared_ptr<HUDTest> HUDTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<HUDTest>(new HUDTest(context));
        }

        void HUDTest::run()
        {
            _lines();
        }

        void HUDTest::_lines()
        {
            // Nothing open.
            models::HUDData data;
            FTK_CHECK("(No file)" == models::getHUDText(models::HUDItem::FileName, data));
            FTK_CHECK(models::getHUDText(models::HUDItem::Info, data).empty());
            FTK_CHECK(models::getHUDText(models::HUDItem::Cache, data).empty());
            FTK_CHECK(models::getHUDText(models::HUDItem::Render, data).empty());
            FTK_CHECK("LUT: -" == models::getHUDText(models::HUDItem::LUT, data));
            FTK_CHECK(models::getHUDText(models::HUDItem::ColorPicker, data).empty());

            // Audio alone: no frames per second to speak of.
            data.path = ftk::Path("/shots/a.wav");
            data.ioInfo.audio = tl::AudioInfo(2, tl::AudioType::F32, 48000);
            data.timeLabel = "00:00:01:00";
            FTK_CHECK("a.wav" == models::getHUDText(models::HUDItem::FileName, data));
            FTK_CHECK("Time: 00:00:01:00" == models::getHUDText(models::HUDItem::Time, data));

            // With video.
            data.path = ftk::Path("/shots/a.mov");
            data.ioInfo.video.push_back(ftk::ImageInfo(1920, 1080, ftk::ImageType::RGBA_U8));
            data.fps = 24.0;
            data.droppedFrames = 2;
            const std::string time = models::getHUDText(models::HUDItem::Time, data);
            FTK_CHECK(time.find("24.00 FPS") != std::string::npos);
            FTK_CHECK(time.find("2 dropped") != std::string::npos);
            data.missing = true;
            data.heldFrom = 10;
            FTK_CHECK("(10)" == models::getHUDMissingText(data));
            FTK_CHECK("Time: 00:00:01:00(10),  24.00 FPS,   2 dropped" == models::getHUDText(models::HUDItem::Time, data));
            data.heldFrom.reset();
            FTK_CHECK("Time: 00:00:01:00(-),  24.00 FPS,   2 dropped" == models::getHUDText(models::HUDItem::Time, data));
            data.missing = false;
            FTK_CHECK(time == models::getHUDText(models::HUDItem::Time, data));

            // The line keeps its width, and where the frames per second are,
            // as missing frames come and go.
            data.missingWidth = 4;
            FTK_CHECK("Time: 00:00:01:00,      24.00 FPS,   2 dropped" == models::getHUDText(models::HUDItem::Time, data));
            data.missing = true;
            FTK_CHECK("Time: 00:00:01:00(-),   24.00 FPS,   2 dropped" == models::getHUDText(models::HUDItem::Time, data));
            data.missing = false;
            data.missingWidth = 0;
            const ftk::Path movie = data.path;
            data.path = ftk::Path("/shots/a.1.exr");
            data.path.setSeq({ ftk::FrameSeq(1, 3), ftk::FrameSeq(8, 1010) });
            FTK_CHECK("Time: 00:00:01:00,        24.00 FPS,   2 dropped" == models::getHUDText(models::HUDItem::Time, data));
            data.path.setSeq({ ftk::FrameSeq(1, 1010) });
            FTK_CHECK(time == models::getHUDText(models::HUDItem::Time, data));
            data.path = movie;
            FTK_CHECK(models::getHUDText(models::HUDItem::Info, data).find("V: ") == 0);
            FTK_CHECK(models::getHUDText(models::HUDItem::Info, data).find(", A: ") != std::string::npos);
            FTK_CHECK(models::getHUDText(models::HUDItem::Render, data).find("Render: 1920x1080") == 0);

            // A picture decoded smaller than the media says so, and one
            // decoded whole says nothing more.
            FTK_CHECK(models::getHUDText(models::HUDItem::Info, data).find("decoded") == std::string::npos);
            {
                std::vector<tl::VideoFrame> frames(1);
                FTK_CHECK(!models::getHUDDecodedSize(frames).isValid());
                tl::VideoLayer layer;
                layer.image = ftk::Image::create(ftk::ImageInfo(960, 540, ftk::ImageType::RGB_U8));
                frames[0].layers.push_back(layer);
                FTK_CHECK(!models::getHUDDecodedSize(frames).isValid());
                frames[0].layers[0].size = ftk::Size2I(1920, 1080);
                FTK_CHECK(ftk::Size2I(960, 540) == models::getHUDDecodedSize(frames));
                auto decoded = data;
                decoded.decodedSize = models::getHUDDecodedSize(frames);
                FTK_CHECK(models::getHUDText(models::HUDItem::Info, decoded).find(" (decoded at 960x540), A: ") != std::string::npos);
            }
            data.cacheInfo.videoPercentage = 50.F;
            FTK_CHECK(models::getHUDText(models::HUDItem::Cache, data).find("50% V") != std::string::npos);
            data.lutOptions.enabled = true;
            data.lutOptions.fileName = "/luts/show.cube";
            FTK_CHECK("LUT: show.cube" == models::getHUDText(models::HUDItem::LUT, data));
        }
    }
}
