#ifndef PLZ_STUB_NETDB_H
#define PLZ_STUB_NETDB_H
#include <sys/socket.h>
#define EAI_FAIL 4
struct addrinfo { int ai_flags, ai_family, ai_socktype, ai_protocol; socklen_t ai_addrlen; struct sockaddr *ai_addr; char *ai_canonname; struct addrinfo *ai_next; };
#define getaddrinfo stub_getaddrinfo
#define freeaddrinfo stub_freeaddrinfo
int getaddrinfo(const char *, const char *, const struct addrinfo *, struct addrinfo **);
void freeaddrinfo(struct addrinfo *);
#endif
