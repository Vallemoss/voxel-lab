// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1

#pragma once
#include "Preview.hpp"
#include <thread>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
namespace studio {
// One running job, one replaceable request, one mailbox for the GL thread.
class Worker {
    struct Job {
        Recipe recipe;
        bool draft;
        unsigned revision;
    };
    std::mutex mutex;
    std::condition_variable cv;
    std::optional<Job> queued;
    std::atomic<unsigned> revision{0};
    Snapshot result;
    bool busyDraft = false, stop = false, failed = false;
    std::jthread thread;
    void loop() {
        for (;;) {
            std::unique_lock lock(mutex);
            cv.wait(lock, [&] { return stop || queued.has_value(); });
            if (stop)
                return;
            auto job = std::move(*queued);
            queued.reset();
            busyDraft = job.draft;
            lock.unlock();
            auto stale = [&] { return revision.load() != job.revision; };
            Snapshot snapshot;
            try {
                snapshot = generate(job.recipe, job.draft, stale);
            } catch (const std::exception &) {
                snapshot.reset();
            }
            lock.lock();
            busyDraft = false;
            if (!stale()) {
                failed = !snapshot;
                result = std::move(snapshot);
            }
        }
    }

  public:
    Worker() : thread([this] { loop(); }) {}
    ~Worker() {
        {
            std::lock_guard lock(mutex);
            stop = true;
            ++revision;
        }
        cv.notify_one();
    }
    bool request(const Recipe &r, bool draft) {
        std::lock_guard lock(mutex);
        if (draft && (busyDraft || result || (queued && queued->draft)))
            return false;
        failed = false;
        result.reset();
        queued = Job{r, draft, ++revision};
        cv.notify_one();
        return true;
    }
    bool error() {
        std::lock_guard lock(mutex);
        return failed;
    }
    Snapshot take() {
        std::lock_guard lock(mutex);
        return std::move(result);
    }
};
} // namespace studio
