Concurrent Clients,Total Operations,Elapsed Time (s),Throughput (ops/sec)
1,10000,0.2243,44588.78
4,40000,0.2318,172580.07
16,160000,0.9190,174099.74
64,640000,3.5894,178301.29


Analysis

throughput scales linearly when going from 1 client to 4 clients jumping from about 44k to 172k ops per second. 
after 4 clients performance completely plateaus. 
jumping all the way to 16 and 64 clients barely increases the throughput staying stuck around 178k ops per second. 
this happens because the server only has 4 worker threads running to process the queue. 
adding more clients just forces them to wait in line since the cpu cores are already maxed out doing hash table lookups.
