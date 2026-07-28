CC      = gcc
CFLAGS  = -Wall -Wextra -g

TARGETS = signal_demo \
          pipe_basic pipe_broken pipe_capacity \
          echo_server echo_client echo_server_concurrent

all: $(TARGETS)

signal_demo: signal_demo.c
	$(CC) $(CFLAGS) -o $@ $<

pipe_basic: pipe_basic.c
	$(CC) $(CFLAGS) -o $@ $<

pipe_broken: pipe_broken.c
	$(CC) $(CFLAGS) -o $@ $<

pipe_capacity: pipe_capacity.c
	$(CC) $(CFLAGS) -o $@ $<

echo_server: echo_server.c
	$(CC) $(CFLAGS) -o $@ $<

echo_client: echo_client.c
	$(CC) $(CFLAGS) -o $@ $<

echo_server_concurrent: echo_server_concurrent.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS)

.PHONY: all clean
