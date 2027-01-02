// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <ftk/TestLib/ITest.h>

namespace djv
{
    namespace models_tests
    {
        class AdjustmentsTest : public ftk::test::ITest
        {
        protected:
            AdjustmentsTest(const std::shared_ptr<ftk::Context>&);

        public:
            static std::shared_ptr<AdjustmentsTest> create(
                const std::shared_ptr<ftk::Context>&);

            void run() override;

        private:
            void _values();
            void _enabled();
            void _label();
            void _levelsHistogram();
        };
    }
}
