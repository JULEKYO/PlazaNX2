#ifndef PLZ_STUB_POLL_H
#define PLZ_STUB_POLL_H
#define POLLOUT 4
struct pollfd { int fd; short events, revents; };
#define poll stub_poll
int poll(struct pollfd *, unsigned, int);
#endif
