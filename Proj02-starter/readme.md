# CprE 3080 Project 2: Mini-KV Server

## 1. Build and Run Instructions

**To build the server:**
```bash
make clean
make

**To build the benchmark client**
make bench

**To run the server:**
./kvserver <port> <num_workers> <num_buckets> [sweeper_interval_ms]
# Example: ./kvserver 9000 4 16 500

**To run the benchmark client:**
./bench_client <host> <port> <num_clients> <ops_per_client> <read_pct>
# Example: ./bench_client localhost 9000 10 2000 90


Stage Status

Stage 1: complete and tested

Stage 2: Complete.

Stage 3: Complete.

Stage 4: Complete.

Bonus Stage: Not Done.

Bugs: IDK

Design Decisions

Lock granularity

used single table-wide rwlock instead of fine grained bucket locks. 
single lock prevents deadlocks and is way easier to write. 
bench marks with high read percentage show rwlock is super fast because multiple readers dont block each other. 
write heavy workloads would be bad with this but for mostly reads it performs great.

Worker pool sizing

scaling from 1 to 4 or 8 workers increases thruput linearly because threads process queue faster.
going up to 32 or 64 threads makes performance drop. 
cpu spends way too much time context switching instead of doing actual work. 
lock contention also gets worse with too many threads fighting for write access.

Sweeper coordination

sweeper thread takes global write lock for entire table scan.
holding write lock for huge tables freezes server and blocks incoming requests. 
dealt with this by adding lazy expiration in get function. 
get checks timestamp and returns not found if expired even if sweeper didnt delete it yet.
this lets sweeper sleep longer so server doesnt freeze under load.
