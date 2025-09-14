#include "include/shell.h"

void check_background_jobs() {
    int status;
    int child_pid;

    // Iterate backwards through the job list. This is safer when removing elements.
    for (int i = job_count - 1; i >= 0; i--) {
        // Use waitpid with WNOHANG to check status without blocking the shell.
        child_pid = waitpid(jobs[i].pgid, &status, WNOHANG);

        // A child_pid > 0 means the state of a process in the job has changed.
        if (child_pid > 0) {
            
            // Case 1: The process terminated normally.
            if (WIFEXITED(status)) {
                printf("%s with pid %d exited normally\n", jobs[i].command, jobs[i].pgid);
            } 
            // Case 2: The process was terminated by a signal (abnormal exit).
            else if (WIFSIGNALED(status)) {
                printf("%s with pid %d exited abnormally\n", jobs[i].command, jobs[i].pgid);
            }

            // Ensure the message is printed immediately.
            fflush(stdout); 
            
            // Whether the exit was normal or abnormal, the job is finished and must be removed.
            remove_job_by_pgid(jobs[i].pgid);
        }
    }
}


void remove_job_by_pgid(int pgid) {
    int found_idx = -1;
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pgid == pgid) {
            found_idx = i;
            break;
        }
    }
    if (found_idx != -1) {
        for (int i = found_idx; i < job_count - 1; i++) {
            jobs[i] = jobs[i + 1];
        }
        job_count--;
    }
}

int find_job_by_id(int job_id) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].job_id == job_id) return i;
    }
    return -1;
}

int find_job_by_pgid(int pgid) {
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].pgid == pgid) return i;
    }
    return -1;
}