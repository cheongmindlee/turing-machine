#include "machine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * FInd which column the symbol is in
*/
int symbol_index(char symbol) {
    if(symbol == '0'){
        return 0;
    } else if (symbol == '1'){
        return 1;
    } else if(symbol == '_'){
        return 2;
    }

    return -1;
}

/* check if the machine has halted
*/
void check_state(task_info_t* task){
    if(task->state == task->machine->accept){
        task->status = ACCEPT;
    } else if (task->state == task->machine->reject) {
        task->status = REJECT;
    }
}

/*
 * initialize a machine and put its input on its tape
*/
int task_init(task_info_t* task, Machine* machine, char* input){
    int length = strlen(input);

    // check that all characters are in the alphabet
    for (int i = 0; i < length; i++){
        if(input[i] != '0' && input[i] != '1'){
            return -1;
        }
    }

    // create space on the tape and put initalize it with the input and blanks
    task->tape_size = length + 3;
    task->tape = malloc(task->tape_size);

    task->head = 1;
    memset(task->tape, '_', task->tape_size);
    memcpy(task->tape + task->head, input, length);

    //initialize the machine
    task->machine = machine;
    task->state = machine->start;
    task->steps = 0;
    task->status = RUNNING;

    // in case we have a machien that starts accpeting or rejecting
    check_state(task);
    return 0;
}

/*
 * run one step of computation
*/
void step(task_info_t* task){
    if (task->status != RUNNING) {
        return;
    }

    // Find the transition rule we would follow at our current configuration
    char symbol = task->tape[task->head];
    int column = symbol_index(symbol);

    Rules rule = task->machine->rules[task->state][column];

    if (!rule.defined) {
        task->status = REJECT;
        return;
    }

    // update configuration
    task->tape[task->head] = rule.write;
    task->head += rule.move;
    task->state = rule.next_state;
    task->steps++;

    // update the state after computation
    check_state(task);
}

// Free memory
void task_destroy(task_info_t* task){
    free(task->tape);
}