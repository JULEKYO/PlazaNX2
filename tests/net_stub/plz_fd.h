/* Force-included for https_client_switch2.c only, after the system headers. */
#include <fcntl.h>
#include <unistd.h>
#ifndef F_SETFL
#define F_SETFL 4
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK 2048
#endif
int stub_fcntl(int, int, int);
int stub_close(int);
#define fcntl stub_fcntl
#define close stub_close
