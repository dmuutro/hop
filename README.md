# hop

Small stackful coroutine library written in C11 and ARM64 assembly.

Tasks run on a single thread and switch cooperatively. Tested on Apple Silicon.

## Build and run

```sh
make
make test
./build/examples/ping_pong
./build/examples/timer
./build/examples/channel
```

See [examples](examples/) for usage.
