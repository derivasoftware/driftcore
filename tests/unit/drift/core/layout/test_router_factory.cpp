#include <gtest/gtest.h>

#include "drift/core/layout/CurvedRouter.hpp"
#include "drift/core/layout/OrthogonalRouter.hpp"
#include "drift/core/layout/RouterFactory.hpp"
#include "drift/core/layout/Spacing.hpp"

namespace {

/// The one place that names the routers (DS-392).
TEST(TestRouterFactory, TheOrthogonalRouterIsHandedOutAsARouter) {
  const auto router = drift::core::layout::RouterFactory::orthogonal(drift::core::layout::Spacing{});
  ASSERT_NE(router, nullptr);
  EXPECT_NE(dynamic_cast<const drift::core::layout::OrthogonalRouter*>(router.get()), nullptr);
  EXPECT_TRUE(router->lanes());
}

/// The curved router, a state diagram's, is handed out as a router too, one that needs no lanes (DS-443).
TEST(TestRouterFactory, TheCurvedRouterIsHandedOutAsARouterThatNeedsNoLanes) {
  const auto router = drift::core::layout::RouterFactory::curved(drift::core::layout::Spacing{});
  ASSERT_NE(router, nullptr);
  EXPECT_NE(dynamic_cast<const drift::core::layout::CurvedRouter*>(router.get()), nullptr);
  EXPECT_FALSE(router->lanes());
}

}  // namespace
