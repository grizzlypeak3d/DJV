// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <ftk/TestLib/ITest.h>

namespace djv
{
    namespace models_tests
    {
        class ColorModelTest : public ftk::test::ITest
        {
        protected:
            ColorModelTest(const std::shared_ptr<ftk::Context>&);

        public:
            static std::shared_ptr<ColorModelTest> create(const std::shared_ptr<ftk::Context>&);

            void run() override;

        private:
            void _resolve();
            void _labels();
            void _lut();
            void _fitToConfig();
            void _ocioIndexes();
            void _defaults();
        };
    }
}
