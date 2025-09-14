C POSIX Shell

This project is a custom shell implemented in C, designed to be compliant with the POSIX standard. It emulates the core functionalities of a standard Unix shell like bash or zsh, including command parsing, execution of built-in and external commands, I/O redirection, piping, and robust job control.

Features Implemented

The shell supports a wide range of features, organized as follows:

Part A: Core Shell Loop & Parsing

    Dynamic Prompt: Displays a prompt in the format <Username@SystemName:current_path>, correctly shortening the home directory path to ~.

    Input Handling: Accepts and processes user input line-by-line.

    Advanced Parsing: Implements a parser based on a Context Free Grammar to validate command syntax, handling complex arrangements of pipes, redirects, and operators. Whitespace is handled flexibly.

Part B: Shell Intrinsics (Built-in Commands)

    hop [path]: A cd equivalent to change the current working directory. Supports ~ (home), . (current), .. (parent), - (previous), and absolute/relative paths.

    reveal [-al] [path]: An ls equivalent to list directory contents. Supports -a to show hidden files and -l for a one-entry-per-line format. Files are always listed in lexicographical order.

    log: Manages command history, which persists across sessions.

        log: Displays the last 15 commands.

        log purge: Clears all command history.

        log execute <index>: Re-executes a command from history.

Part C: I/O Redirection and Piping

    External Command Execution: Can execute any command found in the system's PATH (e.g., cat, grep, sleep).

    Input Redirection: Redirects standard input from a file using <.

    Output Redirection: Redirects standard output to a file using > (overwrite) and >> (append).

    Piping: Chains multiple commands together, piping the output of one command to the input of the next using |.

Part D: Execution Control

    Sequential Execution: Executes a series of commands one after another using the ; separator.

    Background Execution: Runs a command in the background using the & operator, immediately returning the prompt to the user and printing the job ID and PID. It reports when background jobs complete.

Part E: Advanced Job Control and Signals

    activities: Lists all currently running or stopped background jobs with their PID, command name, and state.

    ping <pid> <signal_number>: Sends a specified signal to a process.

    fg [job_id]: Brings a stopped or background job to the foreground.

    bg [job_id]: Resumes a stopped job in the background.

    Signal Handling:

        Ctrl-C (SIGINT): Interrupts the current foreground process without terminating the shell itself.

        Ctrl-Z (SIGTSTP): Stops the current foreground process and moves it to the background.

        Ctrl-D (EOF): Logs out of the shell, terminating all child processes gracefully.

Build and Run

Prerequisites

    gcc compiler

    make build utility

Compilation

The project is configured to compile using a Makefile that enforces strict POSIX C99 standards. To compile the shell, navigate to the shell directory and run:
Bash

make all

This will create an executable file named shell.out in the same directory.

Running the Shell

To start the shell, execute the compiled binary:
Bash

./shell.out

Project Structure

The project is organized into multiple source and header files to promote modularity and maintainability, as required.

    main.c: Contains the main entry point and the primary read-evaluate-print loop (REPL) of the shell.

    parser.c: Handles the tokenization of the user input string and the parsing logic to validate command syntax.

    execute.c: Manages the execution of commands. It orchestrates piping, I/O redirection, and the separation of sequential and background processes.

    builtins.c: Implements the shell-intrinsic commands such as hop, reveal, log, fg, bg, and activities.

    jobs.c: Contains functions for managing background and stopped jobs, including adding, removing, and checking their status.

    utils.c: Provides miscellaneous utility functions, such as displaying the shell prompt and setting up signal handlers.

    include/shell.h: A central header file containing all necessary includes, function prototypes, and structure definitions used across the project.

    Makefile: The build script used to compile the entire project with the specified POSIX-compliant flags.


S.H.A.M. Protocol Implementation

This project is an implementation of a custom reliable transport protocol, named S.H.A.M., built on top of the unreliable UDP protocol. It simulates several core functionalities of TCP from scratch, including connection management, data sequencing, and acknowledgments. The implementation supports two primary modes of operation: bulk file transfer and real-time interactive chat.

Features

The S.H.A.M. protocol is designed with the following features, based on standard TCP concepts:

1. Core Protocol Design

    Custom Packet Structure: All communication uses a custom sham_packet containing a header (sham_header) and a data payload. The header includes:

        Sequence Number (seq_num): A 32-bit field to ensure data is ordered correctly.

        Acknowledgment Number (ack_num): A 32-bit field for cumulative acknowledgments.

        Flags (flags): 16 bits to manage the connection state (SYN, ACK, FIN) and identify packet types (DATA, META).

        Window Size (window_size): A 16-bit field for receiver-side flow control.

    Connection Management:

        Three-Way Handshake: Establishes connections reliably using a SYN -> SYN-ACK -> ACK sequence.

        Four-Way Handshake: Terminates connections gracefully, ensuring both sides have finished transmitting, using a FIN -> ACK -> FIN -> ACK sequence.

2. Operational Modes

    File Transfer Mode (Default):

        The client sends a specified file to the server.

        The server receives the data, writes it to a local file, and verifies the integrity of the transfer by calculating and printing its MD5 checksum.

    Chat Mode (--chat):

        Provides a bi-directional, real-time command-line chat between the client and server.

        Uses the select() system call to handle I/O from both the network socket and standard input concurrently without threading.

        Typing /quit initiates the graceful termination handshake.

3. Reliability and Testing

    Cumulative Acknowledgments: The receiver (server in file-transfer mode) sends ACKs for the highest in-order sequence number received, improving efficiency.

    Packet Loss Simulation: Both the client and server can be started with an optional loss_rate argument (a float between 0.0 and 1.0) to programmatically drop packets and test the protocol's resilience.

    Verbose Logging: For debugging and evaluation, a detailed log can be generated by setting an environment variable (RUDP_LOG=1). This creates client_log.txt and server_log.txt with timestamped events for packet sends, receives, drops, and more.

4. Current Implementation & Limitations

    The server correctly implements in-order data processing and sends cumulative ACKs for received file data.

    The client's file transfer logic is a simplified, streaming implementation. It does not yet implement a sliding window or retransmission timeouts (RTO) for unacknowledged packets.

    The chat mode is fully functional for bi-directional communication.
    Running the Application

First, start the server in one terminal, then run the client in another.

1. File Transfer Mode

    Terminal 1: Start the Server
    Bash

# Listen on port 8080
./server 8080

# Listen on port 8080 with a 30% packet loss rate
./server 8080 0.3

Terminal 2: Run the Client
Create a sample file to send: echo "Hello, S.H.A.M. Protocol!" > testfile.txt
Bash

    # Connect to server at 127.0.0.1:8080
    # Send 'testfile.txt' and ask server to save it as 'newfile.txt'
    ./client 127.0.0.1 8080 testfile.txt newfile.txt

    After the transfer is complete, the server will print the MD5 hash of newfile.txt.

2. Chat Mode

    Terminal 1: Start the Server in Chat Mode
    Bash

./server 8080 --chat

Terminal 2: Run the Client in Chat Mode
Bash

    ./client 127.0.0.1 8080 --chat

    You can now type messages in either terminal. Type /quit to close the connection.

3. Enabling Verbose Logging

To see the detailed protocol events, set the RUDP_LOG environment variable before running the server and client.
Bash

# Enable logging for this session
export RUDP_LOG=1

# Now run the server and client as described above
./server 8080
./client 127.0.0.1 8080 testfile.txt newfile.txt

This will generate server_log.txt and client_log.txt in the current directory.
Part 3: XV6 Modifications
Part A: System Call getreadcount
Implemented syscall sys_getreadcount() that returns total bytes read by all processes.
User program readcount.c tests the syscall by reading a file and verifying the byte count.
Overflow wraps around to 0.
Part B: CPU Scheduling
Implemented two alternative schedulers:

First-Come-First-Serve (FCFS)

Schedules the runnable process with the earliest creation time.

Enabled via:

make clean; make qemu SCHEDULER=FCFS
Completely Fair Scheduler (CFS)

Tracks virtual runtime of processes, weighted by their nice values.

Maintains fairness and calculates dynamic time slices.

Enabled via:

make clean; make qemu SCHEDULER=CFS
Kernel modifications include:

struct proc extended to store creation time, nice value, weight, and virtual runtime
Scheduler logic updated in kernel/proc.c
Debugging with procdump