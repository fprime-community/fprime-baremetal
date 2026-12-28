# Os::Baremetal::DualFs

`Os::File`, `Os::FileSystem` and `Os::Directory` backed by MicroFs (RAM) and littlefs (flash) at the same time.
Use it when flash writes must not happen inside a caller that masks interrupts. For example, `Svc::PrmDb` holds its
mutex while writing the parameter file, and on MCU a mutex can mask all interrupts.

Choose it in the project configuration:

```cmake
register_fprime_config(
    ProjectConfig
    CHOOSES_IMPLEMENTATIONS
        Os_File_Baremetal_DualFs
    INTERFACE
)
```

## Routing

| Path | Backend |
|---|---|
| `/ram`, `/ram/...` | MicroFs. Register each file as an alias, e.g. `MicroFs::registerAlias("/ram/param.db", "/bin0/file0")` |
| `/flash`, `/flash/...` | littlefs, with the `/flash` prefix removed |
| anything else | littlefs, unchanged |

- Renaming between RAM and flash returns `EXDEV_ERROR`, so `Os::FileSystem::moveFile` copies and removes instead.
- `getFreeSpace("/")` returns `NOT_SUPPORTED`; use `"/flash"`. littlefs walks the filesystem to count free blocks,
  and `Svc::SystemResources` asks for `/` every cycle from a guarded port.
- littlefs reads flash, so every flash path must be used with interrupts enabled: not from guarded ports or while
  holding an `Os::Mutex` on targets where that masks interrupts.
- MicroFs reports every configured slot as an existing file in `getPathType`/`exists`. Open the file to find out
  whether it has been written.
- Call `MicroFs::MicroFsInit` and `LittleFsOsal::configure` (with a mounted `LittleFs::FileSystem`) before use. RAM
  files keep working if the flash filesystem fails to mount.
- RAM contents are lost on reset. Persisting them is the application's responsibility.
- All littlefs buffers, file slots (8) and directory slots (4) are static. MicroFs allocates once, from the
  `Fw::MemAllocator` given to `MicroFsInit`.

## Durability

Flash writes are committed by `flush()` or `close()`; a reset before that returns the file to its previous committed
state. Only `OPEN_SYNC_WRITE` commits on every write. `WaitType::WAIT` does not: it is the default for every write, and
appending after a commit makes littlefs erase and copy a block, so each small write would cost a sector erase.
`close()` cannot report an error, so call `flush()` first where a failed commit matters.

## Unit tests

`DualFsTest` is registered in builds that choose this implementation.
