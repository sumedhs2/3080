# Mini-KV: A multithreaded key-value server

The server accepts socket requests and passes work to a pool of threads. It uses a table-wide reader-writer lock, so lookups can overlap while updates and cleanup are serialized. A lookup checks the expiry time itself, which lets the background sweeper run less often.

## Run it locally

On a Unix-like system with GCC and POSIX threads, build the server and client from this directory.

```sh
make
make bench
./kvserver 9000 4 16 500
```

In a second terminal:

```sh
./bench_client localhost 9000 10 2000 90
```

The example uses four workers, 16 buckets, and a 500 ms sweep interval. The client runs 2,000 operations per connection with 90% reads. Vary the read mix and worker count to see where lock contention begins to limit throughput.
