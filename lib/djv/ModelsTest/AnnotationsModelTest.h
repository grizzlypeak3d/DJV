// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <ftk/TestLib/ITest.h>

namespace djv
{
    namespace models_tests
    {
        class AnnotationsModelTest : public ftk::test::ITest
        {
        protected:
            AnnotationsModelTest(const std::shared_ptr<ftk::Context>&);

        public:
            static std::shared_ptr<AnnotationsModelTest> create(
                const std::shared_ptr<ftk::Context>&);

            void run() override;

        private:
            void _strokes();
            void _erase();
            void _pick();
            void _clearFrame();
            void _clearSources();
            void _removeSource();
            void _undo();
            void _serialize();
            void _liveStroke();
            void _timeMap();
        };
    }
}
