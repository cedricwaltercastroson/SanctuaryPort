// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_FILESYSTEM_H
#define SANC_NATIVE_FILESYSTEM_H
/* Native Win32 directory traversal; retain CRT UTF-8 paths (manifest) and
 * the existing guest directory record serialization. Never expose WIN32 data
 * structures directly to guest code. */
#if defined(_WIN32)
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>
#ifndef S_ISDIR
#define S_ISDIR(m) (((m)&_S_IFMT)==_S_IFDIR)
#endif
#ifndef S_ISREG
#define S_ISREG(m) (((m)&_S_IFMT)==_S_IFREG)
#endif
typedef SRWLOCK SancFileLock;
#define SANC_FILE_LOCK_INIT SRWLOCK_INIT
static inline void sanc_file_lock(SancFileLock *l) { AcquireSRWLockExclusive(l); }
static inline void sanc_file_unlock(SancFileLock *l) { ReleaseSRWLockExclusive(l); }
typedef struct { char d_name[1024]; } SancDirEntry;
typedef struct { HANDLE handle; WIN32_FIND_DATAW data; int first; SancDirEntry entry; } SancDirectory;
static inline SancDirectory *sanc_opendir(const char *path) {
    wchar_t pattern[2048];
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,pattern,2045);
    if (!n) { errno=EINVAL; return NULL; }
    pattern[n-1]=L'\\'; pattern[n]=L'*'; pattern[n+1]=0;
    SancDirectory *d=calloc(1,sizeof(*d));
    if (!d) { errno=ENOMEM; return NULL; }
    d->handle=FindFirstFileW(pattern,&d->data);
    if (d->handle==INVALID_HANDLE_VALUE) {
        DWORD e=GetLastError();
        /* An empty directory can return ERROR_FILE_NOT_FOUND. */
        pattern[n-1]=0;
        DWORD a=GetFileAttributesW(pattern);
        if (e!=ERROR_FILE_NOT_FOUND || a==INVALID_FILE_ATTRIBUTES || !(a&FILE_ATTRIBUTE_DIRECTORY)) {
            free(d); errno=compat_errno_from_win32(e); return NULL;
        }
    }
    d->first=1; return d;
}
static inline SancDirEntry *sanc_readdir(SancDirectory *d) {
    if (d->handle==INVALID_HANDLE_VALUE) return NULL;
    for (;;) {
        if (d->first) d->first=0;
        else if (!FindNextFileW(d->handle,&d->data)) return NULL;
        if (WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,d->data.cFileName,-1,
                                d->entry.d_name,sizeof(d->entry.d_name),NULL,NULL)) return &d->entry;
    }
}
static inline void sanc_closedir(SancDirectory *d) {
    if (d->handle!=INVALID_HANDLE_VALUE) FindClose(d->handle);
    free(d);
}
#else
#include <pthread.h>
#include <dirent.h>
typedef pthread_mutex_t SancFileLock;
#define SANC_FILE_LOCK_INIT PTHREAD_MUTEX_INITIALIZER
#define sanc_file_lock pthread_mutex_lock
#define sanc_file_unlock pthread_mutex_unlock
typedef DIR SancDirectory;
typedef struct dirent SancDirEntry;
#define sanc_opendir opendir
#define sanc_readdir readdir
#define sanc_closedir closedir
#endif
#endif
