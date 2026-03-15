#include <condition_variable>
#include <iostream>
#include <deque>
#include <functional>
#include <mutex>
#include <queue>
#include <vector>
#include <thread>


struct alignas(64) Worker {
    std::condition_variable cv;
    std::mutex m;
    std::queue<std::function<void()> > tasks;
};

class TaskSystem {
public:
    TaskSystem() {
        workers.reserve(threads_count);
        for (unsigned int i = 0; i < threads_count; i++) {
            workers.emplace_back(std::make_unique<Worker>());
        }

        threads.reserve(threads_count);
        for (unsigned int i = 0; i < threads_count; i++) {
            threads.emplace_back(&TaskSystem::run, this, i);
        }
    }

    ~TaskSystem() {
        {
            std::unique_lock lock(m);
            isQuit = true;
        }

        for (const auto &w: workers) {
            w->cv.notify_one();
        }

        for (auto &t: threads) {
            t.join();
        }
    }

    template<typename F>
    void async(F &&f) {
        ++active_tasks;
        auto i = index++;
        {
            for (unsigned int j = 0; j < threads_count; j++) {
                if (tryPush(f, *workers[(i + j) % threads_count])) {
                    return;
                }
            }

            std::unique_lock<std::mutex> lock(workers[i]->m);
            workers[i % threads_count]->tasks.push(std::forward<F>(f));
        }

        workers[i % threads_count]->cv.notify_one();
    }

    void wait() {
        unsigned int val;
        while ((val = active_tasks.load(std::memory_order_acquire)) != 0)
            active_tasks.wait(val);
    }

    unsigned int getThreadsCount() const{
        return threads_count;
    }
private:
    unsigned int index = 0;
    std::vector<std::thread> threads;
    std::mutex m;
    std::condition_variable finished_cv;
    unsigned int threads_count{std::thread::hardware_concurrency()};
    std::atomic<bool> isQuit{false};
    //std::atomic<unsigned int> index{0};
    std::atomic<unsigned int> active_tasks{0};

    std::vector<std::unique_ptr<Worker> > workers;

    void run(unsigned int i) {
        while (true) {
            std::function<void()> f;
            {
                for (unsigned int j = 0; j < threads_count; j++) {
                    if (tryPop(f, *workers[j])) break;
                }

                if (!f) {
                    std::unique_lock<std::mutex> lock(workers[i]->m);
                    workers[i]->cv.wait(lock, [this, i]() {
                        return !workers[i]->tasks.empty() || isQuit;
                    });
                    if (isQuit && workers[i]->tasks.empty()) {
                        break;
                    }
                    f = std::move(workers[i]->tasks.front());
                    workers[i]->tasks.pop();
                }

                f();

                if (--active_tasks == 0)
                    active_tasks.notify_all();
            }
        }
    }

    bool tryPop(std::function<void()> &f, Worker &w) {
        std::unique_lock lock(w.m, std::try_to_lock);
        if (!lock.owns_lock() || w.tasks.empty()) return false;
        f = std::move(w.tasks.front());
        w.tasks.pop();
        return true;
    }

    template<typename F>
    bool tryPush(F &&f, Worker &w) {
        {
            std::unique_lock lock(w.m, std::try_to_lock);
            if (!lock.owns_lock()) return false;
            w.tasks.emplace(std::forward<F>(f));
        }

        w.cv.notify_one();
        return true;
    }
};
