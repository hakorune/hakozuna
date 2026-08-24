#ifndef H8_TEST_THREAD_H
#define H8_TEST_THREAD_H

#include <stdint.h>
#include <stdlib.h>

typedef void* h8_test_thread_ret_t;

#define H8_TEST_THREAD_RETVAL(code) ((void*)(uintptr_t)(code))
#define H8_TEST_THREAD_RETVAL_PTR(ptr) (ptr)

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

typedef struct H8TestThreadStart {
  h8_test_thread_ret_t (*fn)(void*);
  void* arg;
  void* result;
} H8TestThreadStart;

typedef struct h8_test_thread_t {
  HANDLE handle;
  H8TestThreadStart* start;
} h8_test_thread_t;

static DWORD WINAPI h8_test_thread_trampoline(void* arg) {
  H8TestThreadStart* start = (H8TestThreadStart*)arg;
  start->result = start->fn(start->arg);
  return 0;
}

static int h8_test_thread_create(h8_test_thread_t* thread,
                                 h8_test_thread_ret_t (*fn)(void*),
                                 void* arg) {
  H8TestThreadStart* start = (H8TestThreadStart*)calloc(1, sizeof(*start));
  if (!start) {
    return -1;
  }
  start->fn = fn;
  start->arg = arg;
  thread->start = start;
  thread->handle =
      CreateThread(NULL, 0, h8_test_thread_trampoline, start, 0, NULL);
  if (!thread->handle) {
    free(start);
    thread->start = NULL;
    return -1;
  }
  return 0;
}

static int h8_test_thread_join(h8_test_thread_t thread, void** out) {
  if (WaitForSingleObject(thread.handle, INFINITE) != WAIT_OBJECT_0) {
    if (thread.handle) {
      CloseHandle(thread.handle);
    }
    free(thread.start);
    return -1;
  }
  if (out) {
    *out = thread.start ? thread.start->result : NULL;
  }
  if (thread.handle) {
    CloseHandle(thread.handle);
  }
  free(thread.start);
  return 0;
}

#else

#include <pthread.h>

typedef pthread_t h8_test_thread_t;

static int h8_test_thread_create(h8_test_thread_t* thread,
                                 h8_test_thread_ret_t (*fn)(void*),
                                 void* arg) {
  return pthread_create(thread, NULL, fn, arg);
}

static int h8_test_thread_join(h8_test_thread_t thread, void** out) {
  return pthread_join(thread, out);
}

#endif

#endif
