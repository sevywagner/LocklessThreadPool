#include <iostream>
#include "ThreadPool.h"
#include <atomic>
#include <cassert>

int main() {
  constexpr int expected_ctr_res = 1000;
  ::std::atomic<int> ctr{ 0 };
  ::std::vector< ::std::future< void > > futures;

  auto *tp = ThreadPool::get_thread_pool();
  for (int i = 0; i < expected_ctr_res; i++) {
    futures.push_back(tp->submit< void >([&ctr] { ctr++; }));
  }

  for (auto &f: futures)
    f.wait();

  assert(ctr == expected_ctr_res);  
  return 0;
}
