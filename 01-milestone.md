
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