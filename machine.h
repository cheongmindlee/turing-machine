#pragma once

#include <stdbool.h>

#define MAX_STATES 100


// store information on transitions
typedef struct {
  bool defined;
  char write;
  int move;
  int next_state;
} Rules;

// store information of a type of TM
typedef struct {
  int num_states;
  int start;
  int accept;
  int reject;
  Rules rules[MAX_STATES][3];
} Machine;

// say what a state a machine is in
typedef enum {
    RUNNING,
    ACCEPT,
    REJECT,
    LOOPING
} TaskStatus;

// store information about a specific TM
typedef struct task_info {
    const Machine* machine;
    int state;
    char* tape;
    int tape_size;
    int head;
    long steps;
    TaskStatus status;
} task_info_t;

// get the column of a symbol
int symbol_index(char symbol);

// initialize a machine with input on tape
int task_init(task_info_t* task, Machine* machine, char* input);

// run one step of computation
void step(task_info_t* task);

// Free memory
void task_destroy(task_info_t* task);