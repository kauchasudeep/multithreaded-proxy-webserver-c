Imagine building a small server that sits between users and websites.

When multiple clients request websites simultaneously:

1. Your server accepts their connections.
2. It assigns requests to worker threads.
3. Multiple threads process different requests concurrently.
4. It caches previously downloaded responses.
5. It prevents multiple threads from corrupting shared cache data.
6. It limits the number of simultaneous connections using semaphores.
7. It handles clients disconnecting unexpectedly.

This project will allow you to demonstrate practically:

- TCP socket programming
- Multithreading
- Concurrency vs. parallelism
- Mutex and semaphore
- Race conditions and deadlocks
- Producer-consumer architecture
- Thread pools
- Shared memory and synchronization
- HTTP request/response handling
- Performance benchmarking

And importantly, you can build it incrementally without needing to understand everything beforehand.

## **1. What makes your version different?**

I looked through the repository you shared. Its main components include:

- A multithreaded proxy server.
- Semaphore-based synchronization.
- Locking for concurrency.
- An LRU cache.
- HTTP request parsing and forwarding.

It also identifies limitations such as fixed-size cache entries and incomplete handling of websites that load multiple resources. Its suggested extensions include multiprocessing and additional HTTP methods.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



I don't want you to simply recreate those features. I want you to build a project that demonstrates that you understand the underlying operating-system concepts.

Here is what I would add:

**Your proposed architecture**

**Multiple HTTP clients**

Client 1 · Client 2 · Client 3 · ...

TCP connection handler

**Shared request queue**

Mutex + Semaphore

**Thread pool**

Worker 1

Worker 2

Worker 3

Each worker independently processes a client request

**Shared LRU cache**

Mutex-protected

**Origin servers**

HTTP forwarding

**Monitoring and performance dashboard**

Requests · Cache hits · Latency · Throughput · Errors

The performance monitoring part is particularly useful because you can demonstrate the actual benefits of concurrency rather than just claiming that your server is multithreaded.

# **2. Step-by-step development roadmap**

I would divide this into eight milestones. Do not move to the next milestone until you can explain the previous one without looking at the tutorial.



Milestone 1

**Build a basic single-client HTTP proxy**



[Demystifying Proxy Servers: How They Direct and Secure Your Web Traffic](https://images.openai.com/static-rsc-4/lxJIdFu5tT7w1zZisJbbaBTJAYeeLuUDRsE0rvA61r34e_oE9AMQWthT1RlAKuq2dk0sB8VcovLhRLp5zgIleFj-zd6kP4mPSaUBQIVU5dlTdShfzaFj_JIH9GhcT0vupA5OVz4CklHiOjgrw_s74vTxqMEPAK8eTe0-tUgh64s?purpose=inline)

[blog.thenetworkguy.org](https://blog.thenetworkguy.org/demystifying-proxy-servers-how-they-direct-and-secure-your-web-traffic/?utm_source=chatgpt.com)

**Goal:** Make a client send an HTTP request through your proxy to another server.

Start with a single-threaded implementation.

What you need to implement:

1. Create a TCP socket using `socket()`.
2. Bind it to a port using `bind()`.
3. Listen for connections using `listen()`.
4. Accept a client using `accept()`.
5. Read the HTTP request using `recv()`.
6. Extract the destination host and port.
7. Connect to the destination server.
8. Forward the request using `send()`.
9. Receive the response and send it back to the client.

**Concepts you will practice:**

- TCP sockets
- `socket()`, `bind()`, `listen()`, `accept()`
- `connect()`, `send()`, `recv()`
- HTTP request structure
- IP addresses and ports
- Client-server architecture

**Your test:**

Open two terminal windows and use `curl` to request two different HTTP websites through your proxy.

At this stage, process only one client at a time. Don't introduce threads yet.

Deliverable: A working single-client HTTP proxy.



Milestone 2

**Introduce multithreading**



[Multithreading Principles and Patterns](https://images.openai.com/static-rsc-4/B0U1MJeKiyq9LnSXdqZBMbkXVSGKitos-KL8JrTABlz42XS5OcHdFjGUwUpptjQ5bigtmYpT6oT84O9kSTaK4papzZfbOlB9yXIrELx2TMA0_Qv1zCrxoMFHxchR5FBaSqq-7b0UOMohQ_yIlfwWmgqUeIXIhFri999PmbfW_EE?purpose=inline)

[tamerlan.dev](https://tamerlan.dev/multithreading-principles-and-patterns/?utm_source=chatgpt.com)

Now let's introduce the first major concept.

Currently, imagine your first client sends a request to a server that takes 10 seconds to respond.

During those 10 seconds, your proxy is stuck waiting.

What if another client connects during that time?

Your server cannot efficiently handle that client until the first request finishes.

**Your task:** Create a new thread for every accepted client.

For example:

```
while (1) {
    int client_socket = accept(...);

    pthread_t thread;

    pthread_create(
        &thread,
        NULL,
        handle_client,
        &client_socket
    );

    pthread_detach(thread);
}
```

This is illustrative code, not a complete implementation. In particular, don't pass the address of a loop-local socket variable to detached threads; give each thread its own allocated argument.

Learn these functions:

| Function           | Purpose                                             |
| ------------------ | --------------------------------------------------- |
| `pthread_create()` | Create a thread                                     |
| `pthread_join()`   | Wait for a thread                                   |
| `pthread_detach()` | Allow thread resources to be released automatically |
| `pthread_exit()`   | Terminate a thread                                  |

**Experiments:**

- Make 10 clients send requests simultaneously.
- Add a 5-second artificial delay to each request.
- Observe how requests overlap.
- Compare execution time with your single-threaded implementation.

**Important question to answer:** If 100 clients connect, will you create 100 threads?

Think about the resource consumption.

That question leads us to the next milestone.



Milestone 3

**Implement a thread pool**



[Building a Scalable Multithreaded File Server in C | Tyler Crosse](https://images.openai.com/static-rsc-4/ZKhKIzWlg1_7RCPilc6OWh2o9jOv7H9sv4R-WQaurdt1S6f8Wv63Ilm_TzofckDeiXHbzMWF8Grj4FTNQs55qzsky6QFv-8tYGWWCPlLIo_d-R3bV6jT8GYanBLKMbOKL3bE6LO84lSOzsDJUtjLP9f4elBaIwJbOjCDFWL-uuk?purpose=inline)

[tylercrosse.com](https://tylercrosse.com/ideas/2025/gios-pr1/?utm_source=chatgpt.com)

This is where your project starts becoming interesting.

Instead of creating a new thread for every client, create a fixed number of worker threads.

For example:

- 4 worker threads.
- A shared queue that stores client sockets.
- Incoming clients are placed into the queue.
- Available workers pick up requests from the queue.

This is called the **Producer-Consumer problem**.

Understand the two roles:

- Producer: Main server thread accepts connections and adds them to the queue.
- Consumer: Worker threads remove connections and process them.

Your task:

1. Create a queue data structure.
2. Create four worker threads when your server starts.
3. Accept incoming client connections.
4. Push client sockets into the queue.
5. Workers continuously wait for jobs.
6. A worker processes one connection and returns to waiting for another.

**Now introduce synchronization.**

You will need:

| Concept       | Why you need it                       |
| ------------- | ------------------------------------- |
| Mutex         | Protect the shared queue              |
| Semaphore     | Notify workers when work is available |
| Bounded queue | Prevent unlimited queued connections  |

For example, think about what happens if two workers attempt to remove an item from the queue at exactly the same time.

Without synchronization, you could have race conditions.

**Your test:**

Try sending 100 simultaneous requests to a server with only four workers.

You should see that:

- Only four requests can be actively processed at a time.
- Other requests wait in the queue.
- Workers pick up new requests as they become available.

This is one of the most important milestones in the entire project.



Milestone 4

**Understand mutex, semaphore and race conditions through experiments**



Don't just implement these concepts. Intentionally break your application to understand why they exist.

Create a shared variable:

```
int total_requests = 0;
```

Every worker increments this variable whenever it completes a request.

Initially:

```
total_requests++;
```

Run 10,000 requests from multiple threads.

You might notice that your final count is incorrect.

Why?

Because incrementing a variable involves reading, modifying and writing. These operations can overlap.

Now introduce a mutex:

```
pthread_mutex_lock(&mutex);

total_requests++;

pthread_mutex_unlock(&mutex);
```

Run the experiment again.

Your counter should now be correct.

**Experiments you should perform:**

| Experiment                          | What you learn                 |
| ----------------------------------- | ------------------------------ |
| Increment without mutex             | Race conditions                |
| Increment with mutex                | Mutual exclusion               |
| Remove semaphore notification       | Workers can remain asleep      |
| Add semaphore notification          | Worker wake-up synchronization |
| Lock two mutexes in opposite orders | Deadlock                       |
| Add a bounded queue                 | Resource management            |

One important distinction:

- A mutex protects access to a shared resource.
- A semaphore controls access to a limited resource or signals that an event/resource is available.

For your producer-consumer queue, you can use:

- `empty_slots` semaphore: How many empty queue positions exist?
- `available_jobs` semaphore: How many jobs are waiting?
- `queue_mutex`: Who can modify the queue?

This is a classic bounded producer-consumer implementation.



Milestone 5

**Implement an LRU caching system**



[When Memory is Limited: The Story of LRU vs LFU Cache | by Patilpriti | Mar, 2026 | Medium](https://images.openai.com/static-rsc-4/OMwdiWozCz1O48I2FPYvfJLid_dmXChAEVrWf7sUyvOKkethBC5U2qcNUCRnxGujam-754pvIUuUjUBfbpvD07QCtPCd8_GpRlYpJZoJoO4IBWpBevoGqXJsEuS17EdHSoQxXYAhp8INC1G0INJnFDZbPIvvgYK5q5wl5El3D4o?purpose=inline)

[medium.com](https://medium.com/%40patilpriti1930/when-memory-is-limited-the-story-of-lru-vs-lfu-cache-a9a526cc4f7d?utm_source=chatgpt.com)

Now introduce caching.

Imagine 20 users request the same webpage.

Without caching, your proxy might download that webpage 20 times.

With caching:

1. First request reaches the origin server.
2. Proxy receives the response.
3. Proxy stores the response in its cache.
4. Second request checks the cache.
5. If the response is available and fresh, return it without contacting the origin server.

Implement an LRU (Least Recently Used) cache.

Learn these concepts:

- Hash map for fast cache lookup.
- Doubly linked list for tracking usage.
- Mutex for protecting shared cache data.
- Cache hit and cache miss.
- Cache expiration (TTL).
- Maximum cache size and eviction.

**A challenge:** What happens if two threads request the same URL simultaneously and neither finds it in the cache?

Both might download the same resource.

Try to solve this problem. You can eventually implement per-key request coordination (also called request coalescing).

That would be an excellent feature to discuss in interviews.



Milestone 6

**Introduce performance monitoring**



This is where I would make your project stand out from a typical tutorial implementation.

Build a simple monitoring interface or terminal dashboard.

Track:

| Metric          | What it tells you             |
| --------------- | ----------------------------- |
| Total requests  | Number of requests handled    |
| Active workers  | Currently processing requests |
| Queue size      | Pending requests              |
| Cache hits      | Requests served from cache    |
| Cache misses    | Requests forwarded to origin  |
| Average latency | Average response time         |
| Maximum latency | Slowest request               |
| Error count     | Failed requests               |
| Requests/second | Throughput                    |

For example:

```
====================================
       PROXY SERVER MONITOR
====================================

Total Requests       : 10,000
Active Workers       : 4
Queue Size           : 12

Cache Hits           : 6,500
Cache Misses         : 3,500
Cache Hit Ratio      : 65%

Average Latency      : 42 ms
Requests Per Second  : 250

Failed Requests      : 3
====================================
```

These are illustrative numbers, not expected performance.

You can expose these statistics through a separate HTTP endpoint such as:

```
http://localhost:8080/stats
```

For the first version, even a terminal dashboard is enough.



Milestone 7

**Build a load-testing client**



[Running with Locust Cloud — Locust 2.42.6 documentation](https://images.openai.com/static-rsc-4/Kzg2nm3q7DlVot1dM5MDjBcwsNPcubTpmfLeJaZMcqr_F-ViUWbqGDvmAwbVDQGmffPhTylfUqEhslZNbE5Yy1uZDK3RyljQtCCmGMOX1B2QCBU0nLOTUMsQKL6_CNWAUHhEU_AMbnoI4mZrk66WkAE2jp_5bY-dvgQwUhswSPY?purpose=inline)

[docs.locust.io](https://docs.locust.io/en/2.42.6/locust-cloud/docs.html?utm_source=chatgpt.com)

Now build another small program: a load-testing client.

This client will generate requests to your proxy.

Allow the user to specify:

```
./load_test --host localhost --port 8080 \
            --clients 100 --requests 1000
```

The client should:

1. Create multiple client threads.
2. Send HTTP requests simultaneously.
3. Record request start and completion times.
4. Record successful and failed requests.
5. Calculate average response time.
6. Calculate requests per second.
7. Calculate p50, p95 and p99 latency.

Now you can compare different server architectures.

**Your benchmark experiments:**

| Configuration        | What to investigate      |
| -------------------- | ------------------------ |
| Single-threaded      | Baseline performance     |
| Thread per client    | Cost of creating threads |
| 2-worker thread pool | Limited concurrency      |
| 4-worker thread pool | Increased concurrency    |
| 8-worker thread pool | Additional concurrency   |
| 4 workers + caching  | Effect of cache hits     |

Don't assume that eight workers will always outperform four. Thread scheduling, network delays, CPU availability and lock contention can change the results.

This is where you demonstrate that you understand the difference between concurrency and parallelism.



Milestone 8

**Advanced extensions**



Only attempt these after the previous milestones work.

Here are some features that can turn your project into a genuinely impressive systems-programming portfolio piece.

[About SafeSquid Secure Web Gateway](https://images.openai.com/static-rsc-4/kgoWA36J3hmKuwZipYR7GvjDSaecn-El9z1Pf0mv3iQW935Qio9MCWTTzG5vWpJQq7oX1-k6XYM7cNwK7s2_faotPomAeW0MfXo4yYiXWrQLBfiatnC2ia6GJznEflTmrTUbF_GUxVeuSMD4VlNafG92uvTHKeiTmobiqie6n7g?purpose=inline)

**1. Domain filtering**

Block requests to configured domains using a blacklist. Demonstrates request inspection and access control.

Intermediate

[The two friends of a distributed systems engineer: timeouts and retries | Contentful](https://images.openai.com/static-rsc-4/8xjpMv8BvogRfP6lcGq-RpM9Kb_mdYnQyCA_5RxdNkYi3A8u9pxjpi8YbFAYKtFQTUHBhjMrC80irIOcqvr0-vQMNgYzMcBsEFtXiRUHI3gN9SWR6FDOOMgOVBFvF7DTk1_HkvFkn5__5fCDLVRQZaWw9cTzVDgJqhzdcwaPWKY?purpose=inline)

**2. Timeout and error handling**

Handle slow origin servers, disconnected clients and failed connections without blocking the entire server.

Intermediate

[Building a shell commands interpreter similar to BASH from scratch with C (Part 1 Theory) | by HichamElMefeddel | Medium](https://images.openai.com/static-rsc-4/kU61QWXTL_SYCd660JYy6yKO5QGgdImpa2I-OqNp0n0pqMVBuc8BVEcllJXYUHgj1Y9dIoGI1jJpuGJHp3YnPXEP0_SdvQNde5-BytRe8XMeSxeHnYrQBJhOk9LoiKhox3we4w-i7Cxb2avzrudGUeXlGVUhqGNP6EBko_0QZy0?purpose=inline)

**3. Event-driven architecture using epoll**

Build another version using non-blocking sockets and `epoll`. Compare it against your thread-pool implementation.

Advanced

[NGINX系列之进程模型 - Tango的博客 | Tango's Blog](https://images.openai.com/static-rsc-4/-54kHtuvue6JGK6m0ytA9DlHIUxDCQoAB70zOJHGC3S_LW2DC6U0kR9WnsHbpWbzJmmI5fZhh_yeoXTm5ZxoQCsdQk9AauYh20bSsTgVOEEVOOrlE6fFTdOawbGhhQfQX43kS7NPJvyaz-NJoPBLEKIotjE2o0MWXE671oy_4OA?purpose=inline)

**4. Multiprocessing**

Build a separate version using processes and compare it with multithreading.

Advanced

[Choosing a proxy for web scraping](https://images.openai.com/static-rsc-4/vnE6jqvLo_ZxTVvtiW4zuOj_ofBifT7YxHJdqUnUlFSnLedM0_EL1wiJVjAgIMgFDv_VC8z32OC70F0tYz_OvCrQ3RIdsUDszb1aucwzMvO9en09FC7c7HaGTn99kbF2Hug6ywocwac37jcL71qSeRCJz9PkVxp2E8CuSBObHVs?purpose=inline)

**5. HTTPS support**

Learn TLS tunnelling using the HTTP CONNECT method. This is more involved than basic HTTP forwarding.

Advanced

# **3. Suggested project structure**

I recommend using C initially because you're already studying POSIX sockets and pthreads. Don't switch languages halfway through.

Organize your project like this:

```
concurrent-proxy/
│
├── src/
│   ├── main.c
│   ├── server.c
│   ├── client_handler.c
│   ├── socket_utils.c
│   ├── http_parser.c
│   │
│   ├── thread_pool.c
│   ├── task_queue.c
│   ├── synchronization.c
│   │
│   ├── cache.c
│   ├── lru.c
│   │
│   └── metrics.c
│
├── include/
│   ├── server.h
│   ├── thread_pool.h
│   ├── task_queue.h
│   ├── cache.h
│   └── metrics.h
│
├── tests/
│   ├── test_queue.c
│   ├── test_cache.c
│   ├── test_thread_pool.c
│   └── test_concurrency.c
│
├── benchmarks/
│   └── load_test.c
│
├── docs/
│   └── architecture.md
│
├── Makefile
├── README.md
└── LICENSE
```

You don't need to create all these files on day one. Create them as you reach the relevant milestones.

**One important development note:** Since you're working on a MacBook, I recommend developing and testing this project inside an Ubuntu Docker container. macOS has differences in POSIX semaphore support, particularly `sem_init()` for unnamed semaphores. Linux will give you a more straightforward environment for this project.

# **4. How long should you spend building this?**

I don't want you spending three months trying to build a perfect proxy server.

Here is a realistic six-week schedule, assuming around 1–2 hours of focused work daily.

| Week | Target                        | Expected result                       |
| ---- | ----------------------------- | ------------------------------------- |
| 1    | Single-client proxy           | TCP + HTTP forwarding                 |
| 2    | Multithreading                | Multiple clients handled concurrently |
| 3    | Thread pool + synchronization | Mutex, semaphore, producer-consumer   |
| 4    | LRU cache                     | Shared thread-safe caching            |
| 5    | Metrics + load testing        | Performance comparisons               |
| 6    | Testing + documentation       | Portfolio-ready project               |

My advice: A properly tested project with the first seven milestones is better than an unfinished project with ten advanced features.

# **5. How will this look on your CV?**

Once you have completed and benchmarked it, you can write something like this:

**Concurrent HTTP Proxy Server | C, POSIX Threads, TCP/IP, Linux**

- Developed a multithreaded HTTP proxy server using a fixed-size worker thread pool and producer-consumer architecture to handle concurrent client connections.
- Implemented thread-safe request queuing and synchronization using POSIX mutexes and semaphores, preventing race conditions during shared-resource access.
- Designed an LRU-based response caching mechanism to reduce redundant upstream requests and improve response latency.
- Built a concurrent load-testing utility to benchmark throughput, request latency, cache hit ratios, and worker-pool performance under varying client loads.
- Evaluated different concurrency configurations to investigate thread scheduling, synchronization overhead, and server scalability.

Only include the features and performance claims you have actually implemented and measured.

# **6. Resources I recommend**

You don't need to purchase a course. These are excellent references for this project.

[Amazon.com](https://images.openai.com/static-rsc-4/uq9ZmnFJl93oDoM1xIqGq5K8beu6dEHQP92lwcKNzq41t2tiIqlsorxKJ3jMVxBqdp8RopItC-5_dwh5kgOy_Ng3ycmRl9aejc0nBCxJ2k8rBku4mIJG2zQxeKpg16PpYa8dtwhFWsZHYKkDHU-icaKGsMvhtoagxl3hy1Ecd0M?purpose=inline)

**1. Beej's Guide to Network Programming**

Start here

Excellent explanations of sockets, TCP, client-server communication and network programming.

[Read the free guide](https://beej.us/guide/bgnet/?utm_source=chatgpt.com)

[Operating Systems, Three Easy Pieces](https://images.openai.com/static-rsc-4/C2sgRMl1lFeLsjEUuywN5KqSP_vdrFjL6knDggLkViXSO9eznFZPRmfJR7h7x_krrUCnTf-pEmhbCiczPKAIYMFdagst0EZuHtsYkeBhIkQie0EMSl4o27Zzhd5opCcHYExxBVLtDvOh1rjCW5DzfOAztqNr5G-SaZnnHzzstek?purpose=inline)

**2. Operating Systems: Three Easy Pieces**

Particularly useful chapters:

- Concurrency and threads
- Locks
- Condition variables
- Semaphores

[Read the free textbook](https://pages.cs.wisc.edu/~remzi/OSTEP/?utm_source=chatgpt.com)

[PPT - Concurrency PowerPoint Presentation, free download - ID:5474115](https://images.openai.com/static-rsc-4/ErAHDHe1e3itK-VTeaye4CnLYHMTYrb7lnUxKguOboqlByQ9EgMKKxYSIZQ07-zSNmD6lkLL0a4-3AyUaFS0i3c-AT_djCrxippfVXyHNycuItD6GvYUHCszWUcFLQXnn8hiOGCn1b6zqoua1HFsrsUWme-DXRCRtcZFbA-7HNA?purpose=inline)

**3. Linux man-pages**

Use these as your reference while implementing the project.

[Linux system call documentation](https://man7.org/linux/man-pages/?utm_source=chatgpt.com)

[How to Perform Memory Leak Test Using Valgrind | PDF](https://images.openai.com/static-rsc-4/YPbpWCRWocjc5Pc8uCqBondIywe10DcOC81Qe-ueYYY0AE4ISzxwK1aqsbLtbgsLVvf7xOBK_v0je7kdjYDQkXtUEI_Pmx8FeiDN5MlF7ZMAomrrEYcOucp0dbuCN_T8P6s0o6BrBLzTEyFsEojmeVjJga29HQrI8X20MkN1D6w?purpose=inline)

**4. Valgrind and ThreadSanitizer**

Learn to detect memory leaks, invalid memory access and data races.

[Valgrind documentation](https://valgrind.org/docs/manual/?utm_source=chatgpt.com) · [ThreadSanitizer documentation](https://clang.llvm.org/docs/ThreadSanitizer.html?utm_source=chatgpt.com)

# **7. How I would evaluate your understanding**

I want you to be able to answer these questions without referring to your source code.

**Self-assessment**

0/6 explored

**1. Why shouldn't we create a new thread for every incoming client?**

Reveal explanation

**2. Why do we need both a mutex and a semaphore in the producer-consumer queue?**

Reveal explanation

**3. What happens if we remove the mutex protecting our cache?**

Reveal explanation

**4. Does having eight threads mean eight requests execute in parallel?**

Reveal explanation

**5. What is the difference between pthread_join() and pthread_detach()?**

Reveal explanation

**6. Why might increasing the worker count reduce performance?**

Reveal explanation

# **8. My final recommendation: Don't start coding everything yet.**

I want you to approach this like an actual engineering project.

Start with three rules:

1. **Understand before implementing:** Try to write the logic yourself before looking at the original repository.
2. **Experiment before optimizing:** Intentionally introduce race conditions, remove locks, change worker counts and observe what happens.
3. **Document your decisions:** Explain why you chose a thread pool, why you used a semaphore, what limitations you encountered and how you measured performance.

One more thing: Don't aim to implement HTTP/1.1 completely in your first version. Start with simple HTTP GET requests, proper response forwarding and correct handling of partial `send()`/`recv()` operations. Add caching only when you can correctly handle response boundaries and basic cache-control rules.

**I would start with Milestone 1 and spend the first few days building a proxy without a single thread.**

That will give you a strong foundation for everything that follows.

And as you progress, I can act as your project mentor: you can share your code, and we can review the architecture, debug concurrency issues, discuss why a particular synchronization mechanism is necessary, and gradually turn this into a portfolio-quality systems programming project.