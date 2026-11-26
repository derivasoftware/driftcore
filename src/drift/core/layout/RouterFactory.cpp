#include "drift/core/layout/RouterFactory.hpp"

#include "drift/core/layout/CurvedRouter.hpp"
#include "drift/core/layout/OrthogonalRouter.hpp"

namespace drift {
namespace core {
namespace layout {

std::unique_ptr<IRouter> RouterFactory::orthogonal(const Spacing& spacing) { return std::make_unique<OrthogonalRouter>(spacing); }

std::unique_ptr<IRouter> RouterFactory::curved(const Spacing& spacing) { return std::make_unique<CurvedRouter>(spacing); }

}  // namespace layout
}  // namespace core
}  // namespace drift
