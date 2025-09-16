# Lockless Thread Pool: A thread pool built from a lockless, non-blocking concurrent queue

This queue was originally to be used for the <a href="https://github.com/sevywagner/CNum">CNum Library</a>, however with the design of the current machine learning model implementations, the coarse-grained, locking queue proved to have perf advantages. This queue is great for workers that accept larger tasks, and will be more effecient than coarse-grained locking queues in such situations, but when submitting many small tasks, performance could be brought down. 

## Highlights
- Entirely lock free other than the semaphore that prevents busy spin on worker threads
- Queue design inspired by <a href="https://www.cs.rochester.edu/~scott/papers/1996_PODC_queues.pdf">Micheal & Scott non-blocking queue</a>
- Effecient design
- No AI generated code used in the making of this utility

## Build
```bash
mkdir build && cd build
cmake ..
make
```

## Simple test
One simple test designed to ensure the queue works as it should
```bash
# Still in build dir
./src/main 
# Will print error message if it fails and nothing if it succeeds
```
