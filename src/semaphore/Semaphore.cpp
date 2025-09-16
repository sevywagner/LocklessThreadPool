#include "Semaphore.h"

Semaphore::Semaphore() {
  _ctr.store(0, ::std::memory_order_release);
}

void Semaphore::inc() {
  _ctr++;
  _permit_cv.notify_one();
}

void Semaphore::acquire_permit() {
  if (_ctr.load(::std::memory_order_acquire) == 0) {
    ::std::unique_lock<::std::mutex> lock(_permit_mtx);
    _permit_cv.wait(lock, [this] { return _ctr.load(::std::memory_order_acquire) > 0; });
  }
  
  _ctr--;
}

void Semaphore::wake_all_waiting() {
  _permit_cv.notify_all();
}
