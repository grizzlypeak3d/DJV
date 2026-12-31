// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <ftk/TestLib/ITest.h>

namespace djv
{
    namespace models_tests
    {
        class ViewportModelTest : public ftk::test::ITest
        {
        protected:
            ViewportModelTest(const std::shared_ptr<ftk::Context>&);

        public:
            static std::shared_ptr<ViewportModelTest> create(
                const std::shared_ptr<ftk::Context>&);

            void run() override;

        private:
            void _behavior();
            void _colorAdjustments();
            void _colorPicker();
            void _persistence();
        };
    }
}
