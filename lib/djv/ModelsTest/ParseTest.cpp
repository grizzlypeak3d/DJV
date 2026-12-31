// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/ParseTest.h>

#include <djv/Models/Parse.h>

#include <ftk/Core/Path.h>

namespace djv
{
    namespace models_tests
    {
        ParseTest::ParseTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::ParseTest")
        {}

        std::shared_ptr<ParseTest> ParseTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<ParseTest>(new ParseTest(context));
        }

        void ParseTest::run()
        {
            // A printf frame number becomes the run of '#' a path takes:
            // as many as the padding, or one.
            FTK_CHECK("render.####.exr" == models::seqWildcard("render.%04d.exr"));
            FTK_CHECK("render.#.exr" == models::seqWildcard("render.%d.exr"));
            FTK_CHECK("render.########.exr" == models::seqWildcard("render.%08d.exr"));
            FTK_CHECK("render_###" == models::seqWildcard("render_%03d"));

            // A width without a zero pads with spaces, which is not a
            // padding of a file name.
            FTK_CHECK("render.#.exr" == models::seqWildcard("render.%4d.exr"));

            // The last one of the file's name, and never the directory's.
            FTK_CHECK("v%02d.####.exr" == models::seqWildcard("v%02d.%04d.exr"));
            FTK_CHECK("/shots/v%02d/render.####.exr" ==
                models::seqWildcard("/shots/v%02d/render.%04d.exr"));
            FTK_CHECK("/shots/v%02d/render.exr" ==
                models::seqWildcard("/shots/v%02d/render.exr"));
            FTK_CHECK("C:\\shots\\v%02d\\render.####.exr" ==
                models::seqWildcard("C:\\shots\\v%02d\\render.%04d.exr"));

            // Anything else is left as it is.
            FTK_CHECK("render.0001.exr" == models::seqWildcard("render.0001.exr"));
            FTK_CHECK("render.#.exr" == models::seqWildcard("render.#.exr"));
            FTK_CHECK("100%done.exr" == models::seqWildcard("100%done.exr"));
            FTK_CHECK("render.%04dx.exr" == models::seqWildcard("render.%04dx.exr"));
            FTK_CHECK("render_####_v2.exr" == models::seqWildcard("render_%04d_v2.exr"));
            FTK_CHECK("render.%04x.exr" == models::seqWildcard("render.%04x.exr"));
            FTK_CHECK("render.%.exr" == models::seqWildcard("render.%.exr"));
            FTK_CHECK("d" == models::seqWildcard("d"));
            FTK_CHECK(models::seqWildcard("").empty());

            // What comes out is a wildcard to a path, with the padding.
            const ftk::Path path(models::seqWildcard("render.%04d.exr"));
            FTK_CHECK(path.hasSeqWildcard());
            FTK_CHECK(4 == path.getPad());

            // Frame ranges.
            FTK_CHECK(ftk::RangeI64(1, 100) == models::parseFrameRange("1-100"));
            FTK_CHECK(ftk::RangeI64(-10, 20) == models::parseFrameRange("-10-20"));
            for (const std::string value : { "", "1", "1-", "1-100x10", "a-b" })
            {
                bool thrown = false;
                try
                {
                    models::parseFrameRange(value);
                }
                catch (const std::exception&)
                {
                    thrown = true;
                }
                FTK_CHECK(thrown);
            }
        }
    }
}
