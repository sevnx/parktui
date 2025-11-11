FROM gcc:15.2.0-trixie AS builder
WORKDIR /parking-simulator
COPY . .

# Add libtinfo because in debian libncurses depend on it and libtinfo was not included.
RUN BUILD_DIR=build TARGET=app LDFLAGS="-static" LDLIBS="-lncursesw -ltinfo" make


FROM scratch
COPY --from=builder /parking-simulator/build/app /app
COPY --from=builder /usr/share/terminfo /usr/share/terminfo
ENTRYPOINT ["/app"]
