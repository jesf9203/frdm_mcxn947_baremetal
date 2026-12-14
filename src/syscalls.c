/*
 * Llamadas al sistema mínimas para newlib-nano (sin sistema operativo).
 *
 * _write() es el punto donde se conectará la UART para que printf() salga
 * por la consola: basta con enviar los 'len' bytes de 'buf'.
 */

#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>

int _write(int fd, const char *buf, int len)
{
	(void)fd;
	(void)buf;
	return len; /* por ahora se descarta la salida */
}

int _read(int fd, char *buf, int len)
{
	(void)fd;
	(void)buf;
	(void)len;
	return 0;
}

int _close(int fd)
{
	(void)fd;
	return -1;
}

int _fstat(int fd, struct stat *st)
{
	(void)fd;
	st->st_mode = S_IFCHR;
	return 0;
}

int _isatty(int fd)
{
	(void)fd;
	return 1;
}

int _lseek(int fd, int offset, int whence)
{
	(void)fd;
	(void)offset;
	(void)whence;
	return 0;
}

int _getpid(void)
{
	return 1;
}

int _kill(int pid, int sig)
{
	(void)pid;
	(void)sig;
	errno = EINVAL;
	return -1;
}

/* malloc(): crece dentro de la región .heap del linker script. */
void *_sbrk(ptrdiff_t incr)
{
	extern char __HeapBase;
	extern char __HeapLimit;
	static char *s_brk = &__HeapBase;
	char *prev = s_brk;

	if ((s_brk + incr) > &__HeapLimit) {
		errno = ENOMEM;
		return (void *)-1;
	}
	s_brk += incr;
	return prev;
}

void _exit(int status)
{
	(void)status;
	for (;;) {
	}
}
