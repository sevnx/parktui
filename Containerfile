FROM gcc:15.2.0-trixie AS builder
WORKDIR /parking-simulator
COPY . .

RUN BUILD_DIR=build TARGET=app LDFLAGS="-static" make

FROM scratch
COPY --from=builder /parking-simulator/build/app /app
ENTRYPOINT ["/app"]
