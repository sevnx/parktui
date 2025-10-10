# BUILD

For build the project use `make` and `gcc`.

##### Local
Using `make`, `make compile` build the binary using local gcc and local lib. Ensure you have ncurses library.

You can using another compiler using env variable `CC`, `CFLAGS`

#### Container
For simplicity, you can create a container image. Per default it use docker but podman can be use too with override `CONTAINER_ENGINE` env variable.

```bash
CONTAINER_ENGINE=podman make container
```

This command create a image named `parking-simulator:latest` with podman.

Run it with:
```bash
docker run run -it --rm parking-simulator:latest
```

#### Static

Static binary have all includes libraries, Operating système doesn't need libraries.

For building static binary we use container and we extract from the container.

```bash
make build-static
```

This will create binary `build/parking-simulator`.
