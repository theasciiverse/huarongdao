/* Asciiverse, Windows only: <sys/mman.h> and the fcntl() record locks
 * that bookmark.cc uses, over the Windows file API. hrd.h includes this
 * first of the three, so the lock part is here too.
 *
 * mmap() maps a whole file from offset 0, read-only or shared read-write,
 * which is all the bookmarks ask for; munmap() unmaps it. fcntl(F_SETLK)
 * locks or unlocks the whole file without waiting (LockFileEx with
 * LOCKFILE_FAIL_IMMEDIATELY), shared for F_RDLCK, exclusive for F_WRLCK.
 * mkdir() takes the Unix mode argument and ignores it. */
#ifndef AV_WIN_MMAN_H
#define AV_WIN_MMAN_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <io.h>
#include <direct.h>
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define MAP_FAILED ((void *)-1)

static inline void *av_mmap(void *addr, size_t len, int prot, int flags,
                            int fd, long off)
{
	HANDLE f = (HANDLE)_get_osfhandle(fd), m;
	void *p;
	int rw = (prot & PROT_WRITE) != 0;

	(void)addr; (void)flags;
	if (f == INVALID_HANDLE_VALUE || off != 0 || len == 0) {
		errno = EINVAL;
		return MAP_FAILED;
	}
	m = CreateFileMappingA(f, NULL, rw ? PAGE_READWRITE : PAGE_READONLY,
	                       0, 0, NULL);
	if (m == NULL) {
		errno = EACCES;
		return MAP_FAILED;
	}
	p = MapViewOfFile(m, rw ? FILE_MAP_WRITE : FILE_MAP_READ, 0, 0, len);
	CloseHandle(m);	/* the view keeps the mapping alive */
	if (p == NULL) {
		errno = ENOMEM;
		return MAP_FAILED;
	}
	return p;
}

static inline int av_munmap(void *p, size_t len)
{
	(void)len;
	if (!UnmapViewOfFile(p)) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}

#define mmap av_mmap
#define munmap av_munmap

/* fcntl() record locks, whole file only */
#define F_RDLCK 0
#define F_WRLCK 1
#define F_UNLCK 2
#define F_SETLK 6

struct flock {
	short l_type;
	short l_whence;
	long l_start;
	long l_len;
	long l_pid;
};

static inline int av_fcntl_lock(int fd, int cmd, struct flock *fl)
{
	HANDLE f = (HANDLE)_get_osfhandle(fd);
	OVERLAPPED ov;

	if (cmd != F_SETLK || f == INVALID_HANDLE_VALUE) {
		errno = EINVAL;
		return -1;
	}
	ZeroMemory(&ov, sizeof ov);
	if (fl->l_type == F_UNLCK)
		return UnlockFileEx(f, 0, MAXDWORD, MAXDWORD, &ov) ? 0 : (errno = EINVAL, -1);
	if (LockFileEx(f, LOCKFILE_FAIL_IMMEDIATELY
	               | (fl->l_type == F_WRLCK ? LOCKFILE_EXCLUSIVE_LOCK : 0),
	               0, MAXDWORD, MAXDWORD, &ov))
		return 0;
	errno = EAGAIN;
	return -1;
}

#define fcntl av_fcntl_lock

static inline int av_mkdir(const char *path, int mode)
{
	(void)mode;
	return _mkdir(path);
}

#define mkdir av_mkdir

#endif
