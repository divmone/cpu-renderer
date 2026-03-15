// //
// // Created by divmone on 2/14/2026.
// //
//
// #include "TaskSystem.h"
//
//
// TaskSystem::TaskSystem() {
//     threads.reserve(threadsCount);
//     for (unsigned int i = 0; i < threadsCount; ++i) {
//         threads.emplace_back(&TaskSystem::run, this);
//     }
//
//     taskQueues.reserve(threadsCount);
// }
//
// TaskSystem::~TaskSystem() {
//     isQuit = true;
//     cv.notify_all();
//     for (auto& th: threads) {
//         if (th.joinable()) {
//             th.join();
//         }
//     }
// }
//
//
// void TaskSystem::wait() {
//     std::unique_lock lock(m);
//     cv_finished.wait(lock, [this](){return tasks.empty() && active_tasks == 0;});
// }
//
// unsigned int TaskSystem::getThreadsCount() const {
//     return threadsCount;
// }
//
// void TaskSystem::run() {
//     while (true) {
//         std::function<void()> f;
//         {
//             std::unique_lock lock(m);
//             cv.wait(lock, [this](){return !tasks.empty() || isQuit;});
//             if (isQuit && tasks.empty()) break;
//             f = std::move(tasks.front());
//             tasks.pop();
//         }
//
//         f();
//
//         if (--active_tasks == 0) {
//             std::unique_lock lock(m);
//             cv_finished.notify_all();
//         }
//     }
// }
