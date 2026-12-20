#include "Thread.h"
#include "IThreadTask.h"
#include <cassert>

namespace KE
{
static thread_local Thread* thisThread = nullptr;

Thread::Thread(std::string name, std::unique_ptr<IThreadTask> task) : name(name), task(std::move(task))
{
    thread = std::jthread([this](std::stop_token stop)
    {
        thisThread = this;

        while (!stop.stop_requested())
            this->task->Execute(stop);
    });
}

Thread::Thread(std::string name) : name(name)
{
    assert(!thisThread && "This thread has already been assigned to before");
    thisThread = this;
}

Thread& Thread::This()
{
    assert(thisThread && "This thread wasn't created through KE::Thread");
    return *thisThread;
}

}