#include "platform.h"
#include "error_codes.h"
#include <errno.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#endif

const char *nserver_error_string(int error_code) {
  switch (error_code) {
  case NSERVER_OK:
    return "Success";
  case NSERVER_ERROR:
    return "General error";
  case NSERVER_ERROR_OUT_OF_MEMORY:
    return "Out of memory";
  case NSERVER_ERROR_INVALID_ARGUMENT:
    return "Invalid argument";
  case NSERVER_ERROR_NOT_FOUND:
    return "Not found";
  case NSERVER_ERROR_ALREADY_EXISTS:
    return "Already exists";
  case NSERVER_ERROR_PERMISSION_DENIED:
    return "Permission denied";
  case NSERVER_ERROR_TIMEOUT:
    return "Timeout";
  case NSERVER_ERROR_CONNECTION_FAILED:
    return "Connection failed";
  case NSERVER_ERROR_CONNECTION_CLOSED:
    return "Connection closed";
  case NSERVER_ERROR_PROTOCOL_ERROR:
    return "Protocol error";
  case NSERVER_ERROR_BUFFER_OVERFLOW:
    return "Buffer overflow";
  case NSERVER_ERROR_BUFFER_UNDERFLOW:
    return "Buffer underflow";
  case NSERVER_ERROR_IO:
    return "I/O error";
  case NSERVER_ERROR_NETWORK:
    return "Network error";
  case NSERVER_ERROR_THREAD:
    return "Thread error";
  case NSERVER_ERROR_LOCK:
    return "Lock error";
  case NSERVER_ERROR_NOT_SUPPORTED:
    return "Not supported";
  case NSERVER_ERROR_NOT_IMPLEMENTED:
    return "Not implemented";
  case NSERVER_ERROR_STATE:
    return "Invalid state";
  case NSERVER_ERROR_UNKNOWN:
    return "Unknown error";
  default:
    return "Invalid error code";
  }
}

#ifdef _WIN32

NServerError platform_mutex_init(nserver_mutex_t *mutex) {
  if (!mutex)
    return NSERVER_ERROR_INVALID_ARGUMENT;
  InitializeCriticalSection(mutex);
  return NSERVER_OK;
}

void platform_mutex_destroy(nserver_mutex_t *mutex) {
  if (mutex) {
    DeleteCriticalSection(mutex);
  }
}

void platform_mutex_lock(nserver_mutex_t *mutex) {
  EnterCriticalSection(mutex);
}

void platform_mutex_unlock(nserver_mutex_t *mutex) {
  LeaveCriticalSection(mutex);
}

bool platform_mutex_trylock(nserver_mutex_t *mutex) {
  return TryEnterCriticalSection(mutex) != 0;
}

NServerError platform_condition_init(nserver_condition_t *cond) {
  if (!cond)
    return NSERVER_ERROR_INVALID_ARGUMENT;
  InitializeConditionVariable(cond);
  return NSERVER_OK;
}

void platform_condition_destroy(nserver_condition_t *cond) { UNUSED(cond); }

void platform_condition_wait(nserver_condition_t *cond,
                             nserver_mutex_t *mutex) {
  SleepConditionVariableCS(cond, mutex, INFINITE);
}

bool platform_condition_timedwait(nserver_condition_t *cond,
                                  nserver_mutex_t *mutex, uint64_t timeout_ms) {
  return SleepConditionVariableCS(cond, mutex, (DWORD)timeout_ms) != 0;
}

void platform_condition_signal(nserver_condition_t *cond) {
  WakeConditionVariable(cond);
}

void platform_condition_broadcast(nserver_condition_t *cond) {
  WakeAllConditionVariable(cond);
}

typedef struct {
  void *(*func)(void *);
  void *arg;
} thread_wrapper_arg_t;

DWORD WINAPI thread_wrapper(LPVOID param) {
  thread_wrapper_arg_t *wrapper = (thread_wrapper_arg_t *)param;
  void *(*func)(void *) = wrapper->func;
  void *arg = wrapper->arg;
  free(wrapper);
  return (DWORD)(size_t)func(arg);
}

NServerError platform_thread_create(nserver_thread_t *thread,
                                    void *(*func)(void *), void *arg) {
  if (!thread || !func)
    return NSERVER_ERROR_INVALID_ARGUMENT;

  thread_wrapper_arg_t *wrapper =
      (thread_wrapper_arg_t *)malloc(sizeof(thread_wrapper_arg_t));
  if (!wrapper)
    return NSERVER_ERROR_OUT_OF_MEMORY;

  wrapper->func = func;
  wrapper->arg = arg;

  *thread = CreateThread(NULL, 0, thread_wrapper, wrapper, 0, NULL);
  if (*thread == NULL) {
    free(wrapper);
    return NSERVER_ERROR_THREAD;
  }

  return NSERVER_OK;
}

void platform_thread_join(nserver_thread_t thread, void **retval) {
  WaitForSingleObject(thread, INFINITE);
  if (retval) {
    DWORD exit_code;
    GetExitCodeThread(thread, &exit_code);
    *retval = (void *)(size_t)exit_code;
  }
  CloseHandle(thread);
}

void platform_thread_detach(nserver_thread_t thread) { CloseHandle(thread); }

void platform_thread_exit(void *retval) { ExitThread((DWORD)(size_t)retval); }

uint64_t platform_get_time_ms(void) {
  FILETIME ft;
  GetSystemTimeAsFileTime(&ft);
  uint64_t time = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
  return time / 10000ULL;
}

uint64_t platform_get_time_us(void) {
  FILETIME ft;
  GetSystemTimeAsFileTime(&ft);
  uint64_t time = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
  return time / 10ULL;
}

void platform_sleep_ms(uint64_t ms) { Sleep((DWORD)ms); }

void platform_sleep_us(uint64_t us) {
  if (us >= 1000) {
    Sleep((DWORD)(us / 1000));
  } else {
    LARGE_INTEGER frequency;
    LARGE_INTEGER start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    do {
      QueryPerformanceCounter(&end);
    } while ((end.QuadPart - start.QuadPart) * 1000000ULL / frequency.QuadPart <
             (LONGLONG)us);
  }
}

#else

NServerError platform_mutex_init(nserver_mutex_t *mutex) {
  if (!mutex)
    return NSERVER_ERROR_INVALID_ARGUMENT;
  int ret = pthread_mutex_init(mutex, NULL);
  return (ret == 0) ? NSERVER_OK : NSERVER_ERROR_LOCK;
}

void platform_mutex_destroy(nserver_mutex_t *mutex) {
  if (mutex) {
    pthread_mutex_destroy(mutex);
  }
}

void platform_mutex_lock(nserver_mutex_t *mutex) { pthread_mutex_lock(mutex); }

void platform_mutex_unlock(nserver_mutex_t *mutex) {
  pthread_mutex_unlock(mutex);
}

bool platform_mutex_trylock(nserver_mutex_t *mutex) {
  return pthread_mutex_trylock(mutex) == 0;
}

NServerError platform_condition_init(nserver_condition_t *cond) {
  if (!cond)
    return NSERVER_ERROR_INVALID_ARGUMENT;
  int ret = pthread_cond_init(cond, NULL);
  return (ret == 0) ? NSERVER_OK : NSERVER_ERROR_LOCK;
}

void platform_condition_destroy(nserver_condition_t *cond) {
  if (cond) {
    pthread_cond_destroy(cond);
  }
}

void platform_condition_wait(nserver_condition_t *cond,
                             nserver_mutex_t *mutex) {
  pthread_cond_wait(cond, mutex);
}

bool platform_condition_timedwait(nserver_condition_t *cond,
                                  nserver_mutex_t *mutex, uint64_t timeout_ms) {
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  ts.tv_sec += timeout_ms / 1000ULL;
  ts.tv_nsec += (timeout_ms % 1000ULL) * 1000000ULL;
  if (ts.tv_nsec >= 1000000000ULL) {
    ts.tv_sec += 1;
    ts.tv_nsec -= 1000000000ULL;
  }
  return pthread_cond_timedwait(cond, mutex, &ts) == 0;
}

void platform_condition_signal(nserver_condition_t *cond) {
  pthread_cond_signal(cond);
}

void platform_condition_broadcast(nserver_condition_t *cond) {
  pthread_cond_broadcast(cond);
}

NServerError platform_thread_create(nserver_thread_t *thread,
                                    void *(*func)(void *), void *arg) {
  if (!thread || !func)
    return NSERVER_ERROR_INVALID_ARGUMENT;
  int ret = pthread_create(thread, NULL, func, arg);
  return (ret == 0) ? NSERVER_OK : NSERVER_ERROR_THREAD;
}

void platform_thread_join(nserver_thread_t thread, void **retval) {
  pthread_join(thread, retval);
}

void platform_thread_detach(nserver_thread_t thread) { pthread_detach(thread); }

void platform_thread_exit(void *retval) { pthread_exit(retval); }

uint64_t platform_get_time_ms(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (uint64_t)tv.tv_sec * 1000ULL + (uint64_t)tv.tv_usec / 1000ULL;
}

uint64_t platform_get_time_us(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

void platform_sleep_ms(uint64_t ms) {
  struct timespec ts;
  ts.tv_sec = (time_t)(ms / 1000ULL);
  ts.tv_nsec = (long)((ms % 1000ULL) * 1000000ULL);
  nanosleep(&ts, NULL);
}

void platform_sleep_us(uint64_t us) {
  struct timespec ts;
  ts.tv_sec = (time_t)(us / 1000000ULL);
  ts.tv_nsec = (long)((us % 1000000ULL) * 1000ULL);
  nanosleep(&ts, NULL);
}

#endif

NServerError platform_socket_create(nserver_socket_t *sock, int domain,
                                    int type, int protocol) {
  if (!sock)
    return NSERVER_ERROR_INVALID_ARGUMENT;

#ifdef _WIN32
  *sock = socket(domain, type, protocol);
  if (*sock == INVALID_SOCKET) {
    return NSERVER_ERROR_NETWORK;
  }

  unsigned long mode = 1;
  ioctlsocket(*sock, FIONBIO, &mode);
#else
  *sock = socket(domain, type, protocol);
  if (*sock < 0) {
    return NSERVER_ERROR_NETWORK;
  }
#endif

  return NSERVER_OK;
}

void platform_socket_close(nserver_socket_t sock) {
#ifdef _WIN32
  closesocket(sock);
#else
  close(sock);
#endif
}

NServerError platform_socket_bind(nserver_socket_t sock, const char *host,
                                  int port) {
  struct sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons((uint16_t)port);

  if (host) {
    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
      struct hostent *he = gethostbyname(host);
      if (!he)
        return NSERVER_ERROR_NETWORK;
      memcpy(&addr.sin_addr, he->h_addr, he->h_length);
    }
  } else {
    addr.sin_addr.s_addr = INADDR_ANY;
  }

  if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    return NSERVER_ERROR_NETWORK;
  }

  return NSERVER_OK;
}

NServerError platform_socket_listen(nserver_socket_t sock, int backlog) {
  if (listen(sock, backlog) < 0) {
    return NSERVER_ERROR_NETWORK;
  }
  return NSERVER_OK;
}

NServerError platform_socket_accept(nserver_socket_t sock,
                                    nserver_socket_t *client_sock,
                                    char *client_ip, size_t ip_len,
                                    int *client_port) {
  struct sockaddr_in client_addr;
  socklen_t addr_len = sizeof(client_addr);

#ifdef _WIN32
  *client_sock = accept(sock, (struct sockaddr *)&client_addr, &addr_len);
  if (*client_sock == INVALID_SOCKET) {
#else
  *client_sock = accept(sock, (struct sockaddr *)&client_addr, &addr_len);
  if (*client_sock < 0) {
#endif
    return NSERVER_ERROR_NETWORK;
  }

  if (client_ip && ip_len > 0) {
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, (socklen_t)ip_len);
  }

  if (client_port) {
    *client_port = ntohs(client_addr.sin_port);
  }

  return NSERVER_OK;
}

NServerError platform_socket_connect(nserver_socket_t sock, const char *host,
                                     int port) {
  struct sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons((uint16_t)port);

  if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
    struct hostent *he = gethostbyname(host);
    if (!he)
      return NSERVER_ERROR_NETWORK;
    memcpy(&addr.sin_addr, he->h_addr, he->h_length);
  }

  if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    return NSERVER_ERROR_NETWORK;
  }

  return NSERVER_OK;
}

NServerError platform_socket_send(nserver_socket_t sock, const void *data,
                                  size_t len, size_t *sent) {
  ssize_t ret = send(sock, (const char *)data, (int)len, 0);
  if (ret < 0) {
    return NSERVER_ERROR_NETWORK;
  }
  if (sent)
    *sent = (size_t)ret;
  return NSERVER_OK;
}

NServerError platform_socket_recv(nserver_socket_t sock, void *data, size_t len,
                                  size_t *received) {
  ssize_t ret = recv(sock, (char *)data, (int)len, 0);
  if (ret < 0) {
    return NSERVER_ERROR_NETWORK;
  }
  if (received)
    *received = (size_t)ret;
  return NSERVER_OK;
}

NServerError platform_socket_set_nonblocking(nserver_socket_t sock,
                                             bool nonblocking) {
#ifdef _WIN32
  unsigned long mode = nonblocking ? 1 : 0;
  if (ioctlsocket(sock, FIONBIO, &mode) != 0) {
    return NSERVER_ERROR_NETWORK;
  }
#else
  int flags = fcntl(sock, F_GETFL, 0);
  if (flags < 0)
    return NSERVER_ERROR_NETWORK;

  if (nonblocking) {
    flags |= O_NONBLOCK;
  } else {
    flags &= ~O_NONBLOCK;
  }

  if (fcntl(sock, F_SETFL, flags) < 0) {
    return NSERVER_ERROR_NETWORK;
  }
#endif
  return NSERVER_OK;
}
