# littlefs dependency

The files in this directory are the unmodified littlefs v2.11.3 sources from
<https://github.com/littlefs-project/littlefs>, commit
`6cb4e86540eca0d9ba62500a298385c9d863c8be`. They are distributed under the
BSD 3-Clause license in `LICENSE.md`.

The backend builds littlefs with `LFS_NO_MALLOC` and rejects `LFS_MALLOC`
and `LFS_FREE` overrides. The caller must supply the filesystem caches and
lookahead buffer; every open file must use `lfs_file_opencfg` with its own
preallocated cache. The F Prime delegates in `Osal/` provide this from a static
pool of 8 file slots, each with a 256-byte cache.
