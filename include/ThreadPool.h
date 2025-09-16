#ifndef __THREAD_POOL_H
#define __THREAD_POOL_H

#include "ConcurrentQueue.h"

#include <functional>
#include <vector>
#include <thread>
#include <chrono>
#include <iostream>
#include <mutex>
#include <condition_variable>
#include <future>
#include <memory>

using namespace ::std::chrono;
using Func = std::function< void() >;

class ThreadPool {
private:
  ConcurrentQueue< Func > _q;
  int _num_threads;
  std::vector<std::thread> _threads;
  ::std::atomic<bool> _shutdown;

  void worker();

  ThreadPool();
  

public:
  static ThreadPool *get_thread_pool();
  ~ThreadPool();
  
  ThreadPool(const ThreadPool &other) = delete;
  ThreadPool &operator=(const ThreadPool &other) = delete;
  ThreadPool(ThreadPool &&other) = delete;
  ThreadPool &operator=(ThreadPool &&other) = delete;

  void shutdown();

  template<typename T>
  std::future<T> submit(std::function< T() > task) {
    if (_shutdown.load(::std::memory_order::acquire))
      throw ::std::runtime_error("Attempt to submit a task to thread pool after shutdown");

    auto p = std::make_shared< std::promise<T> >();
    std::future<T> fut = p->get_future();
  
    auto func = [p, f = ::std::move(task)] () mutable {
      try {
	if constexpr (std::is_void_v<T>) {
	  f();
	  p->set_value();
	} else {
	  p->set_value(f());
	}
      } catch (...) {
	try {
	  p->set_exception(::std::current_exception());
	} catch (...) {
	  ::std::cerr << "Exception thrown within worker thread and then exception thrown trying to set the promise's exception" << ::std::endl;
	  return;
	}
      }
    };

    HazardPointer::HazardPtrGuard hp_guard;
    _q.enqueue(func, hp_guard);
    return fut;
  }
};

#endif
