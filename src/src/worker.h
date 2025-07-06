#ifndef WORKER_H
#define WORKER_H

#include "constants.h"
#include "job.h"
#include <condition_variable>
#include <mutex>
#include <queue>

struct WorkerContext {
  std::mutex job_mutex;
  std::condition_variable job_cv;
  std::queue<Job> job_queue;
  std::queue<std::pair<Job, payload>> result_queue;
  std::mutex result_mutex;
};

[[noreturn]] void workerThread(WorkerContext &context);

#endif // WORKER_H