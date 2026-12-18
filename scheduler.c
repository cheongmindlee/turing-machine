#include "scheduler.h"
#include <string.h>

// Replaced with task_info in machine.h
// typedef struct task_info {
//   Machine machine;
//   int state_finish;
//   int accepted;
//   int steps;
// } task_info_t;


// Keep track of out machines
#define MAX_TASKS 128
typedef struct scheduler {
    int current_task;
    int num_tasks;
    task_info_t tasks[MAX_TASKS];
} scheduler_t;


// initialize each scheduler
void task_scheduler_init(scheduler_t* scheduler){
    scheduler->current_task = -1;
    scheduler->num_tasks = 0;
}

/*
* Finds the next TM to schedule
* Return
*   int current_task the index of the next task to be run in the tasks array
*/
int schedule_helper(scheduler_t* scheduler, policy_t policy) {
    int old_task = scheduler->current_task;

    // FIFO will keep running the same machine
    if(policy == FIFO && old_task >= 0 && scheduler->tasks[old_task].status == RUNNING){
        return old_task;
    }
    // find the next machine to run and check if it is still running
    for (int i = 1; i <= scheduler->num_tasks; i++) {
        int new_task = (old_task + i) % scheduler->num_tasks;

        if (scheduler->tasks[new_task].status == RUNNING) {
            scheduler->current_task = new_task;
            return new_task;
        }
    }

    return -1;
}


/**
 * Add a Turing machine to the scheduler
 * We need each machine to later have its own separately allocated tape
 */
int task_create(scheduler_t* scheduler, Machine* machine, char* input) {

  // Claim an index for the new task
  int index = scheduler->num_tasks;

  // Initialize the machine and put its string on its tape
  if (task_init(&scheduler->tasks[index], machine, input )!= 0){
    return -1;
  }

  scheduler->num_tasks++;
  return index;
}


/*
 * Handles the accept/reject behavior of our constructions
 * Returns the task status of the computation being done in the scheduler
*/
TaskStatus check_result(scheduler_t* scheduler, operation_t operation, result_t* result) {
    int rejected = 0;
    // We only need a single one to accept for single and union
    if (operation == SINGLE || operation == UNION) {
        for (int i = 0; i <scheduler->num_tasks; i++){
            if(scheduler->tasks[i].status == ACCEPT){
                return ACCEPT;
            }
            if (scheduler->tasks[i].status == REJECT) {
                rejected++;
            }
        }
    }

    // Stop computation if all machiens have rejected
    if (rejected == scheduler->num_tasks){
        return REJECT;
    }

    // Add concatenation behavior later
    result->split = -1; 
    return RUNNING;
}

/*
 * Scheule the TM's to run in round robin fashion or FIFO fashion
*/
void run_scheduler(scheduler_t* scheduler, run_t* run, result_t* result) {

    result->steps = 0;
    result->split = -1;
    
    // Check if the machine starts at a halting state
    result->status = check_result(scheduler, run->operation, result);

    // keep running until we get an answer or reach the maximum number of steps
    while(result->status == RUNNING && result->steps < run->max_steps){

        int index = schedule_helper(scheduler, run->policy);
        if (index == -1) {
            break; 
        }

        // get the machine and ten run only a single step of computation
        task_info_t* task = &scheduler->tasks[index];
        long before = task->steps;
        step(task);
        result->steps += task->steps - before;

        // check if a machine has stopped runing and if it has check its return status
        if(task->status != RUNNING){
            result->status = check_result(scheduler, run->operation, result);
        }

    }

    // check if a machine has gone over run limit
    if (result-> status == RUNNING) {
        result->status = LOOPING;
    }
}

int create_tasks(scheduler_t* scheduler, run_t* run, char* input) {
    // Check for what computation we're doing
    if (run->operation == SINGLE || run->operation == UNION) {
        for(int i = 0; i < run->num_machines; i++){
            // create these tasks for the machines for a schduler
            if(task_create(scheduler, &run->machines[i], input) < 0){
                return -1;
            }
        }
        return 0;
    }
    // add concat here
    return 0;

}


/*
 * Runs the machines in the construction on a given input
*/
int run_input(run_t* run, char* input, result_t* result){
    // create a scheduler
    scheduler_t scheduler;
    task_scheduler_init(&scheduler);

    int success = create_tasks(&scheduler, run, input);
    // create tasks for the given operation and run the code on them
    if(success == 0){
        run_scheduler(&scheduler, run, result);
    } 

    // free tape space of each task
    for(int i = 0; i < scheduler.num_tasks; i++){
        task_destroy(&scheduler.tasks[i]);
    }

    return success;
}
