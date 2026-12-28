#ifndef OS_BAREMETAL_LITTLEFS_NO_MALLOC_H
#define OS_BAREMETAL_LITTLEFS_NO_MALLOC_H

#if !defined(LFS_NO_MALLOC) || defined(LFS_MALLOC) || defined(LFS_FREE)
#error "The bare-metal littlefs backend requires static buffers and no allocator overrides"
#endif

#endif
