# CPRE 3080: Operating systems in C

This Iowa State course gave me a chance to work directly with the operating-system interfaces that shells, schedulers, and servers depend on. The C shell is the best starting point for the repo.

## Projects

| Project | What the code does |
| --- | --- |
| [Shell](Project1/) | Parses commands and wires together built-ins, fork and exec, pipes, and file redirection. |
| [Processes and threads](HW1/) | Compares multiple processes and threads, and examines process state and stack behavior. |
| [Scheduling](lab4/scheduling.c) | Implements the lab's scheduling policies and collects results for comparison. |
| [Synchronization](Lab06/) | Uses small examples to trace missing signals, lost wakeups, and writer starvation. |
| [Virtual memory](canvas/lab7/) | Explores address translation, paging, and TLB behavior in small C programs. |
| [Key-value server](Proj02-starter/) | Contains the server, queue, and client-side benchmark code from the course project. |

On a Unix-like system, run `make -C Project1` to build the shell. The [process lab report](canvas/reports/CPRE3080_Lab2_ReportTemplate.pdf) documents experiments with process creation and scheduling.
