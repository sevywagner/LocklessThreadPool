#ifndef __SEMAPHORE_H
#define __SEMAPHORE_H

#include <atomic>
#include <condition_variable>
#include <mutex>

class Semaphore {
 private:
  ::std::atomic<uint32_t> _ctr;
  ::std::condition_variable _permit_cv;
  ::std::mutex _permit_mtx;
    
 public:
  Semaphore();

  void inc();
  void acquire_permit();

  void wake_all_waiting();
};

#endif
