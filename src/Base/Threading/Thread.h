#pragma once

#include "IThreadTask.h"

#include <functional>
#include <thread>


#include "BaseDLL.h"

namespace KE
{
class BASE_DLL_API Thread
{
  public:
    const std::string name;
  private:
    std::unique_ptr<IThreadTask> task;
    std::jthread                         thread;

  public:
    Thread(std::string name, std::unique_ptr<IThreadTask> task);
    explicit Thread(std::string name);

    Thread(const Thread&)            = delete;
    Thread& operator=(const Thread&) = delete;

    static Thread& This();
};
} // namespace KE