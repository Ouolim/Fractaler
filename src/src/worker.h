#ifndef WORKER_H
#define WORKER_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include "constants.h"
#include "job.h"

struct WorkerContext {
    std::mutex job_mutex;
    std::condition_variable job_cv;
    std::queue<Job> job_queue;

    std::queue<std::pair<Job, payload>> result_queue;
    std::mutex result_mutex;
};

[[noreturn]] void workerThread(WorkerContext& context);

#endif //WORKER_H