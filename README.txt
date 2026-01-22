Build Instructions
To compile both programs, navigate to the root directory where
the Makefile is located and run:
    make all
This command will compile both mmcopier and mscopier programs,
producing the executables in their respective directories.
To remove the compiled object files and executables, use:
    make clean
Task 1: mmcopier
To run mmcopier, navigate to the task1 directory and
execute the program with the following:
    ./mmcopier <n> <source_file> <destination_file>
Where:
<n> is the Number of threads to use (between 1 and 10)
<source_file> is the path to the source file and
<destination_file> is the path to the destination file
so an example of this would be
    ./mmcopier 5 source_dir destination_dir
Task 2: mscopier
To run mscopier, navigate to the task2 directory and execute
the program with:
    ./mscopier <n> <input> <output>
<n> is the Number of threads to use (between 2 and 10)
<input> is the name of the source file and
<output> is the name of the destination file
so an example of this would be:
    ./mscopier 10 dictionary.txt target.txt

    Implementation Details
Synchronization Mechanisms
The programs use pthread locks and condition variables to
manage access to shared resources. Below are the details for each program.

Task1: mmcopier.cpp

Key Sections:
ThreadArgs Structure (Line 10-14):
Holds the source and destination file paths for each thread.

copyFile Function (Line 17-25):
The thread function that copies a file from the source path to the destination path.
The function is straightforward, taking the source and destination paths as arguments
and copying the file content from the source to the destination using file streams.
Locks/Condition Variables: Not required.

Main Function (Line 28-76):
Command-line Argument Handling: The program expects exactly three arguments.
If not provided, it exits with an error message.
Directory Validation: Ensures the source directory exists and is valid.

Thread Creation (Line 50-61):
Each thread is created using pthread_create, which triggers the copyFile function.
The loop iterates over the files in the source directory, assigning each thread its own file to copy.
Locks/Condition Variables: Not used.

Thread Joining (Line 65-69):
The pthread_join function is used to wait for each thread to finish its execution.
Locks/Condition Variables: Not needed here.

Task 2: mscopier
Locks and Condition Variables Implementation
The program uses mutex locks and condition variables to manage access to
shared resources (the queue that stores the lines read from the source file).
Below is a detailed explanation of where these synchronization mechanisms are implemented:

Locks:
Queue Access Mutex (queueMutex):
Location: mscopier.cpp, Line 13 (inside the reader and writer functions as well)
Description: Protects access to the shared queue where lines are stored.
Ensures that only one thread can push or pop from the queue at a time.

Condition Variables:
Queue Not Empty (queueNotEmpty):
Location: mscopier.cpp, Line 14 (inside the writer function)
Description: Used by writer threads to wait until there is
at least one line in the queue to consume.

Queue Not Full (queueNotFull):
Location: mscopier.cpp, Line 15 (inside the reader function)
Description: Used by reader threads to wait until there is
space in the queue to produce a new line.

How It Works
Reader Threads:
Each reader thread reads lines from the source file and places them into a shared queue.
The queue can hold up to 20 lines at a time. If the queue is full,
the reader threads will wait until space becomes available.

Writer Threads:
Writer threads take lines from the shared queue and write them to the destination file.
If the queue is empty, writer threads will wait until new lines are available.

Thread Synchronization:
The program ensures that the order of lines is preserved by maintaining
a lineCounter which keeps track of the order in which lines are read.
Readers and writers are synchronized using the mutexes and condition variables
to prevent race conditions and ensure data consistency.
This approach guarantees that all lines are copied in the correct order,
without duplication or missed lines, and that the program scales effectively with multiple threads.

