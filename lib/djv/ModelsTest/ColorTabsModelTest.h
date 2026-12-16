// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <ftk/TestLib/ITest.h>

namespace djv
{
    namespace models_tests
    {
        class ColorTabsModelTest : public ftk::test::ITest
        {
        protected:
            ColorTabsModelTest(const std::shared_ptr<ftk::Context>&);

        public:
            static std::shared_ptr<ColorTabsModelTest> create(
                const std::shared_ptr<ftk::Context>&);

            void run() override;

        private:
            void _tabs();
            void _settings();
            void _labels();
            void _persistence();
        };
    }
}
