#pragma once
#include "machine.h"

typedef enum {ROUND_ROBIN, FIFO} policy_t;
typedef enum {SINGLE, UNION, CONCAT} operation_t;

typedef struct {
    Machine* machines;
    int num_machines;
    operation_t operation;
    policy_t policy;
    long max_steps;
} run_t;


typedef struct {
    TaskStatus status;
    long steps;
    int split;
} result_t;

/*
 * Runs the machines in the construction on a given input
*/
int run_input(run_t* run, char* input, result_t* result);