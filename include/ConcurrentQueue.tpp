template <typename T>
ConcurrentQueue<T>::ConcurrentQueue() {
  auto *node = new cq_node_t();
  node->next.store(nullptr);
  _head.ht.store({ node, 0 });
  _tail.ht.store({ node, 0 });
}

template <typename T>
void ConcurrentQueue<T>::destruct(cq_node_t *node) {
  while (node != nullptr) {
    auto *tmp_node = node;
    node = node->next.load();
    delete tmp_node;
  }
}

template <typename T>
ConcurrentQueue<T>::~ConcurrentQueue() {
  destruct(_head.ht.load().ptr);
}

template <typename T>
void ConcurrentQueue<T>::enqueue(T val, HazardPointer::HazardPtrGuard &hp_guard) {
  auto *node = new cq_node_t();
  node->val = val;
  node->next.store(nullptr, ::std::memory_order_release);

  while (true) {
    auto tail = _tail.ht.load(::std::memory_order_acquire);
    auto *last = tail.ptr;
    HazardPointer::protect<cq_node_t>(last, hp_guard.get_slot(0));
    if (last != _tail.ht.load(::std::memory_order_acquire).ptr) {
      hp_guard.clear_slot(0);
      continue;
    }

    auto *next = last->next.load(::std::memory_order_acquire);
    if (tail.ptr == _tail.ht.load(::std::memory_order_acquire).ptr) {
      if (next == nullptr) {
	cq_node_t *expected = nullptr;
	if (last->next.compare_exchange_strong(expected, node, ::std::memory_order_release)) {
	  tagged_ptr_t new_tail{ node, tail.ct + 1 };
	  _tail.ht.compare_exchange_weak(tail, new_tail, ::std::memory_order_acq_rel);
	  break;
	}
      } else {
	tagged_ptr_t new_tail{ next, tail.ct + 1 };
	_tail.ht.compare_exchange_weak(tail, new_tail, ::std::memory_order_acq_rel);
      }
    }
  }

  _sem.inc();
  hp_guard.clear_slot(0);
}

template <typename T>
bool ConcurrentQueue<T>::dequeue(T &val, HazardPointer::HazardPtrGuard &hp_guard) {
  _sem.acquire_permit();
  
  while (true) {
    auto head = _head.ht.load(::std::memory_order_acquire);
    auto *first = head.ptr;
    HazardPointer::protect<cq_node_t>(first, hp_guard.get_slot(0));

    if (first != _head.ht.load(::std::memory_order_acquire).ptr) {
      hp_guard.clear_slot(0);
      continue;
    }
    
    auto tail = _tail.ht.load(::std::memory_order_acquire);
    auto *next = first->next.load(::std::memory_order_acquire);
    if (head.ptr == _head.ht.load(::std::memory_order_acquire).ptr) {
      if (first == tail.ptr) {
	if (next == nullptr) {
	  hp_guard.clear_slot(0);
	  return false;
	}

	tagged_ptr_t new_tail{ next, tail.ct + 1 };
	_tail.ht.compare_exchange_weak(tail, new_tail, ::std::memory_order_acq_rel);
      } else {
	HazardPointer::protect<cq_node_t>(next, hp_guard.get_slot(1));
	if (next != first->next.load(::std::memory_order_acquire)) {
	  hp_guard.clear_slot(0);
	  hp_guard.clear_slot(1);
	  continue;
	}

	val = next->val;

	hp_guard.clear_slot(0);
	hp_guard.clear_slot(1);
	
	tagged_ptr_t new_head{ next, head.ct + 1 };
	if (_head.ht.compare_exchange_weak(head, new_head, ::std::memory_order_acq_rel)) {
	  HazardPointer::retire<cq_node_t>(first);
	  return true;
	}
      }
    }
  }
}

// ---- Wake all threads waiting on a condition variable ----
template <typename T>
void ConcurrentQueue<T>::wake_all() {
  _sem.wake_all_waiting();
}

// ---- Check if queue is empty ----
template <typename T>
bool ConcurrentQueue<T>::empty() {
  return _head.ht.load(::std::memory_order_acquire).ptr == _tail.ht.load(::std::memory_order_acquire).ptr;
}
