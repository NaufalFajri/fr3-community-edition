/* Winsock on Linux's sockets, as far as netsys.c uses it. */
#include <winsock2.h>
#undef socket
#undef bind
#undef select
#undef gethostname
#undef gethostbyname
#undef inet_ntoa
#undef SOCK_DGRAM
#undef AF_INET
#undef FD_SETSIZE

/* Linux's own headers define the same names in another way, so only what is needed is declared here. */
extern int *__errno_location(void);
extern int fcntl(int file, int command, ...);
extern int socket(int family, int type, int protocol);
extern int bind(int s, const void *address, unsigned int size);
extern int setsockopt(int s, int level, int option, const void *value, unsigned int size);
extern int getaddrinfo(const char *name, const char *service, const void *hints, void *result);
extern void freeaddrinfo(void *result);
extern int getifaddrs(void *result);
extern void freeifaddrs(void *list);
extern int poll(void *files, unsigned long long count, int timeout);

typedef struct INTERFACE { struct INTERFACE *next; char *name; unsigned int flags; SOCKADDR_IN *address, *mask, *broadcast; void *data; } INTERFACE;		/* struct ifaddrs */
typedef struct { int flags, family, type, protocol; unsigned int size; SOCKADDR_IN *address; char *name; void *next; } ADDRESS;							/* struct addrinfo */
typedef struct { int file; short events, happened; } POLL;

int WSAStartup(unsigned short version, WSADATA *data)
{
	data->wVersion = version;
	return 0;
}

int WSACleanup(void)
{
	return 0;
}

int WSAGetLastError(void)
{
	int error = *__errno_location();

	return error == 11 || error == 115 ? WSAEWOULDBLOCK : error;		/* EAGAIN, EINPROGRESS */
}

/* Windows lets every socket send to the network's broadcast address. */
SOCKET winsock_socket(int family, int type, int protocol)
{
	int s = socket(family, type, protocol);
	int on = 1;

	if (s < 0)
		return INVALID_SOCKET;
	setsockopt(s, 1, 6, &on, sizeof(on));		/* SO_BROADCAST */
	return s;
}

SOCKET WSASocketA(int family, int type, int protocol, void *info, unsigned int group, unsigned int flags)
{
	return winsock_socket(family, type, protocol);
}

/* A socket bound to one address doesn't get what is sent to the broadcast address on Linux, so it's bound to all of them. */
int winsock_bind(SOCKET s, const void *name, int size)
{
	SOCKADDR_IN address = *(const SOCKADDR_IN *)name;

	address.sin_addr.s_addr = 0;
	return bind(s, &address, sizeof(address));
}

int closesocket(SOCKET s)
{
	return close(s);
}

int ioctlsocket(SOCKET s, int command, unsigned int *value)
{
	return command == FIONBIO && !fcntl(s, 4, *value ? 04000 : 0) ? 0 : SOCKET_ERROR;		/* F_SETFL, O_NONBLOCK */
}

/* the interfaces' addresses */
int WSAIoctl(SOCKET s, unsigned int code, void *in, unsigned int in_size, void *out, unsigned int out_size, unsigned int *returned, void *overlapped, void *routine)
{
	INTERFACE_INFO *info = out;
	INTERFACE *list, *item;

	*returned = 0;
	if (code != SIO_GET_INTERFACE_LIST || getifaddrs(&list))
		return SOCKET_ERROR;

	for (item = list; item && *returned + sizeof(*info) <= out_size; item = item->next)
	{
		if (!item->address || item->address->sin_family != 2 || !item->mask || !(item->flags & 1))
			continue;
		memset(info, 0, sizeof(*info));
		info->iiFlags = 1 | (item->flags & 8 ? IFF_LOOPBACK : 0);
		info->iiAddress.AddressIn = *item->address;
		info->iiNetmask.AddressIn = *item->mask;
		info++;
		*returned += sizeof(*info);
	}

	freeifaddrs(list);
	return 0;
}

/* netsys.c only waits until one socket can be written to */
int winsock_select(int count, FD_SET *read, FD_SET *write, FD_SET *except, const TIMEVAL *timeout)
{
	POLL file = {write->fd_array[0], 4};		/* POLLOUT */
	int ready = poll(&file, 1, timeout->tv_sec * 1000 + timeout->tv_usec / 1000);

	write->fd_count = ready > 0;
	return ready;
}

int __WSAFDIsSet(SOCKET s, FD_SET *set)
{
	return set->fd_count && set->fd_array[0] == s;
}

int winsock_gethostname(char *name, int size)
{
	return gethostname(name, size);
}

char *winsock_inet_ntoa(IN_ADDR address)
{
	static char text[16];
	unsigned char *byte = (unsigned char *)&address;

	sprintf(text, "%d.%d.%d.%d", byte[0], byte[1], byte[2], byte[3]);
	return text;
}

HOSTENT *winsock_gethostbyname(const char *name)
{
	static unsigned int address;
	static char *addresses[2];
	static HOSTENT host;
	ADDRESS hints = {0, 2}, *found;

	if (!*name || getaddrinfo(name, NULL, &hints, &found))
		return NULL;
	address = found->address->sin_addr.s_addr;
	addresses[0] = (char *)&address;
	host.h_addr_list = addresses;
	host.h_length = 4;
	freeaddrinfo(found);
	return &host;
}
