#ifndef __CONCURRENT_QUEUE
#define __CONCURRENT_QUEUE

#include "HazardPointer.h"
#include "Semaphore.h"

#include <mutex>
#include <queue>
#include <condition_variable>
#include <atomic>

constexpr size_t CACHE_LINE_SIZE = ::std::hardware_destructive_interference_size;

template <typename T>
class ConcurrentQueue {
private:
  
  struct cq_node_t;

  struct tagged_ptr_t {
    cq_node_t *ptr;
    uint32_t ct;
  };

  struct cq_node_t {
    T val;
    ::std::atomic<cq_node_t *> next;
  };

  // avoid false sharing by putting head and tail on seperate cache lines
  struct alignas(CACHE_LINE_SIZE) ht_wrapper_t {
    ::std::atomic<tagged_ptr_t> ht;
    char padding[CACHE_LINE_SIZE - (sizeof(::std::atomic<tagged_ptr_t>) % CACHE_LINE_SIZE) % CACHE_LINE_SIZE];
  };

  ht_wrapper_t _head, _tail;
  Semaphore _sem;

  void destruct(cq_node_t *node);
  
public:
  ConcurrentQueue();
  ~ConcurrentQueue();

  void enqueue(T val, HazardPointer::HazardPtrGuard &hp_guard);
  bool dequeue(T &val, HazardPointer::HazardPtrGuard &hp_guard);

  void wake_all();

  bool empty();
};

#include "ConcurrentQueue.tpp"

#endif
