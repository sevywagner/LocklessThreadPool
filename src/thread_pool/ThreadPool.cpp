#include "ThreadPool.h"

ThreadPool::ThreadPool() {
  _shutdown.store(false, ::std::memory_order_release);
  _num_threads = std::thread::hardware_concurrency() - 1;

  for (int i = 0; i < _num_threads; i++) {
    _threads.emplace_back(&ThreadPool::worker, this);
  }
}

ThreadPool *ThreadPool::get_thread_pool() {
  static ThreadPool *thread_pool = new ThreadPool();
  return thread_pool;
}

void ThreadPool::shutdown() {
  _shutdown.store(true, ::std::memory_order_release);
  for (auto &t: _threads)
    t.join();
}

ThreadPool::~ThreadPool() {
  _q.wake_all();
  shutdown();
  HazardPointer::flush();
}

void ThreadPool::worker() {
  HazardPointer::HazardPtrGuard hp_guard;
    
  Func func;   
  while (!_shutdown.load(::std::memory_order_acquire)) {
    bool a = _q.dequeue(func, hp_guard);
    if (a)
      func();
  }
}
