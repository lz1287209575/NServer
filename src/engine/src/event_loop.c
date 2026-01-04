#include "event_loop.h"
#include "array_list.h"
#include "mutex.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef __APPLE__
#include <sys/event.h>
#define KQUEUE_BACKEND 1
#else
#define KQUEUE_BACKEND 0
#endif

typedef struct {
  nserver_socket_t sock;
  int events;
  event_callback_t callback;
  void *user_data;
} event_watch_t;

struct event_loop {
  int kq;
  bool running;
  array_list_t *watchers;
  size_t max_events;
  mutex_t *lock;
};

event_loop_t *event_loop_create(size_t max_events) {
  if (max_events == 0)
    max_events = 1024;

#if KQUEUE_BACKEND
  int kq = kqueue();
  if (kq < 0)
    return NULL;
#else
  int kq = -1;
#endif

  event_loop_t *loop = (event_loop_t *)malloc(sizeof(event_loop_t));
  if (!loop) {
#if KQUEUE_BACKEND
    close(kq);
#endif
    return NULL;
  }

  loop->kq = kq;
  loop->running = false;
  loop->max_events = max_events;
  loop->watchers = array_list_create(sizeof(event_watch_t), 1024);
  if (!loop->watchers) {
    free(loop);
#if KQUEUE_BACKEND
    close(kq);
#endif
    return NULL;
  }

  loop->lock = mutex_create();
  if (!loop->lock) {
    array_list_destroy(loop->watchers);
    free(loop);
#if KQUEUE_BACKEND
    close(kq);
#endif
    return NULL;
  }

  return loop;
}

void event_loop_destroy(event_loop_t *loop) {
  if (!loop)
    return;

  if (loop->lock) {
    mutex_destroy(loop->lock);
  }

  if (loop->watchers) {
    array_list_destroy(loop->watchers);
  }

#if KQUEUE_BACKEND
  if (loop->kq >= 0) {
    close(loop->kq);
  }
#endif

  free(loop);
}

NServerError event_loop_add(event_loop_t *loop, nserver_socket_t sock,
                            int events, event_callback_t callback,
                            void *user_data) {
  if (!loop || !callback)
    return NSERVER_ERROR_INVALID_ARGUMENT;

#if KQUEUE_BACKEND
  struct kevent change[2];
  int nchanges = 0;

  if (events & EVENT_READ) {
    EV_SET(&change[nchanges++], sock, EVFILT_READ, EV_ADD | EV_ENABLE, 0, 0,
           NULL);
  }

  if (events & EVENT_WRITE) {
    EV_SET(&change[nchanges++], sock, EVFILT_WRITE, EV_ADD | EV_ENABLE, 0, 0,
           NULL);
  }

  if (nchanges > 0) {
    if (kevent(loop->kq, change, nchanges, NULL, 0, NULL) < 0) {
      return NSERVER_ERROR_IO;
    }
  }
#endif

  event_watch_t watch;
  watch.sock = sock;
  watch.events = events;
  watch.callback = callback;
  watch.user_data = user_data;

  lock_guard_t guard = lock_guard_create(loop->lock);
  NServerError err = array_list_push(loop->watchers, &watch);
  lock_guard_destroy(&guard);

  return err;
}

NServerError event_loop_modify(event_loop_t *loop, nserver_socket_t sock,
                               int events) {
  if (!loop)
    return NSERVER_ERROR_INVALID_ARGUMENT;

#if KQUEUE_BACKEND
  struct kevent change[2];
  int nchanges = 0;

  EV_SET(&change[nchanges++], sock, EVFILT_READ, EV_DELETE, 0, 0, NULL);
  EV_SET(&change[nchanges++], sock, EVFILT_WRITE, EV_DELETE, 0, 0, NULL);
  kevent(loop->kq, change, nchanges, NULL, 0, NULL);

  nchanges = 0;
  if (events & EVENT_READ) {
    EV_SET(&change[nchanges++], sock, EVFILT_READ, EV_ADD | EV_ENABLE, 0, 0,
           NULL);
  }
  if (events & EVENT_WRITE) {
    EV_SET(&change[nchanges++], sock, EVFILT_WRITE, EV_ADD | EV_ENABLE, 0, 0,
           NULL);
  }

  if (nchanges > 0) {
    if (kevent(loop->kq, change, nchanges, NULL, 0, NULL) < 0) {
      return NSERVER_ERROR_IO;
    }
  }
#endif

  lock_guard_t guard = lock_guard_create(loop->lock);

  for (size_t i = 0; i < array_list_size(loop->watchers); i++) {
    event_watch_t watch;
    array_list_get(loop->watchers, i, &watch);

    if (watch.sock == sock) {
      watch.events = events;
      array_list_set(loop->watchers, i, &watch);
      lock_guard_destroy(&guard);
      return NSERVER_OK;
    }
  }

  lock_guard_destroy(&guard);
  return NSERVER_ERROR_NOT_FOUND;
}

NServerError event_loop_remove(event_loop_t *loop, nserver_socket_t sock) {
  if (!loop)
    return NSERVER_ERROR_INVALID_ARGUMENT;

#if KQUEUE_BACKEND
  struct kevent change[2];
  int nchanges = 0;

  EV_SET(&change[nchanges++], sock, EVFILT_READ, EV_DELETE, 0, 0, NULL);
  EV_SET(&change[nchanges++], sock, EVFILT_WRITE, EV_DELETE, 0, 0, NULL);
  kevent(loop->kq, change, nchanges, NULL, 0, NULL);
#endif

  lock_guard_t guard = lock_guard_create(loop->lock);

  for (size_t i = 0; i < array_list_size(loop->watchers); i++) {
    event_watch_t watch;
    array_list_get(loop->watchers, i, &watch);

    if (watch.sock == sock) {
      array_list_remove(loop->watchers, i, NULL);
      lock_guard_destroy(&guard);
      return NSERVER_OK;
    }
  }

  lock_guard_destroy(&guard);
  return NSERVER_ERROR_NOT_FOUND;
}

NServerError event_loop_run(event_loop_t *loop, int timeout_ms) {
  if (!loop)
    return NSERVER_ERROR_INVALID_ARGUMENT;

  loop->running = true;

#if KQUEUE_BACKEND
  struct kevent events[loop->max_events];
  struct timespec ts;
  ts.tv_sec = timeout_ms / 1000;
  ts.tv_nsec = (timeout_ms % 1000) * 1000000;

  int nev = kevent(loop->kq, NULL, 0, events, (int)loop->max_events,
                   timeout_ms >= 0 ? &ts : NULL);

  if (nev < 0) {
    loop->running = false;
    return NSERVER_ERROR_IO;
  }

  for (int i = 0; i < nev; i++) {
    nserver_socket_t sock = (nserver_socket_t)events[i].ident;
    int event_flags = 0;

    if (events[i].filter == EVFILT_READ) {
      event_flags |= EVENT_READ;
    }
    if (events[i].filter == EVFILT_WRITE) {
      event_flags |= EVENT_WRITE;
    }
    if (events[i].flags & EV_ERROR) {
      event_flags |= EVENT_ERROR;
    }

    lock_guard_t guard = lock_guard_create(loop->lock);

    for (size_t j = 0; j < array_list_size(loop->watchers); j++) {
      event_watch_t watch;
      array_list_get(loop->watchers, j, &watch);

      if (watch.sock == sock) {
        if (watch.callback) {
          watch.callback(sock, event_flags, watch.user_data);
        }
        break;
      }
    }

    lock_guard_destroy(&guard);
  }
#else
  UNUSED(timeout_ms);
#endif

  return NSERVER_OK;
}

void event_loop_stop(event_loop_t *loop) {
  if (loop) {
    loop->running = false;
  }
}

bool event_loop_is_running(const event_loop_t *loop) {
  return loop ? loop->running : false;
}
