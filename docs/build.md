# BUILD

For build the project use `make`.

##### Local
Using `make`, `make compile` build the binary using local gcc and local lib. Ensure you have ncurses library.

You can using another compiler using env variable `CC`, `CFLAGS`

#### Container
For simplicity, you can create a container image. Per default it use docker but podman can be use too with override `CONTAINER_ENGINE` env variable.

```bash
CONTAINER_ENGINE=podman make container
```

This command create a image named `parktui:latest` with podman.

Run it with:
```bash
docker run -it --rm -e TERM parktui:latest
```
You must pass through your `TERM` environnement variable with `-e TERM`

#### Static

Static binary have all includes libraries, Operating système doesn't need libraries.

For building static binary we use container and we extract from the container.

```bash
make build-static
```

This will create binary `build/parktui`.

## Known issue

- "undefined reference to" or library not found:

Sometimes compilation failed with "undefined reference to".
Depending on your distro, ncurses shared library can be build with libtinfo included.
For example on debian, `libncursesw.so.6` need `libtinfo.so.6`

```bash
$ readelf -d /lib/x86_64-linux-gnu/libncursesw.so.6

Dynamic section at offset 0x38408 contains 30 entries:
  Tag        Type                         Name/Value
 0x0000000000000001 (NEEDED)             Shared library: [libtinfo.so.6]
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
[...]
```

While arch build ncurses with libtinfo included.
```bash
$ readelf -d /lib/libncursesw.so.6

Dynamic section at offset 0x6cfc0 contains 27 entries:
  Tag        Type                         Name/Value
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
 [...]
```

Check if `libncursesw` depend on libtinfo like in debian. If it does then override `LDLIBS` to add libtinfo `LDLIBS="-lncurses -ltinfo"`.
Anyway the [static method](#static) work fine and doesn't have dependency issues.
