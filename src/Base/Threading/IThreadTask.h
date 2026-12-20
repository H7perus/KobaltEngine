#pragma once

#include <stop_token>

namespace KE
{
class IThreadTask
{
  public:
    virtual ~IThreadTask()                     = default;
    virtual void Execute(std::stop_token stop) = 0;
};

} // namespace KE