#include "translator.h"
#include <stdlib.h>
#include <string.h>

/*
 * take a line and store the information into the machine
*/

int read_line(char* line, Machine* machine) {
    int num;
    int state;
    int next;
    char read;
    char write;
    char move;

    // need to remove comments and ignore empty lines
    line[strcspn(line, "#")] = '\0'; 
    if (sscanf(line, " %c", &read) != 1){
        return 0;
    }

    // Take information like we did in sorted list
    if (sscanf(line, " states %9d", &num) == 1) {
        if(machine->num_states != 0 || num < 1 || num > MAX_STATES){
            return -1;
        }
        machine->num_states = num;
    } else if (sscanf(line, " start %9d", &num) == 1) {

        if (num < 0 || num >= machine->num_states) {
            return -1;
        }

        machine->start = num;
    } else if (sscanf(line, " accept %9d", &num) == 1) {

        if (num < 0 || num >= machine->num_states) {
            return -1;
        }

        machine->accept = num;

    } else if (sscanf(line, " reject %9d", &num) == 1) {

        if (num < 0 || num >= machine->num_states) {
            return -1;
        }

        machine->reject = num;

    } else {
        // Take in the transition rules
        if (sscanf(line, "%9d %c %c %c %9d", &state, &read, &write, &move, &next) != 5) {
            return -1;
        }

        // find which column to place this rule at
        int column = symbol_index(read);

        Rules* rule = &machine->rules[state][column];

        rule->defined = true;
        rule->write = write;
        rule->next_state = next;
        if (move == 'R'){
            rule->move = 1;
        } else {
            rule->move = -1;
        }
    }

    return 0;
}

/*
 * Read a description of a machien and turn it into a TM
*/

int read_tm(FILE* file, Machine* machine){

    char* line = NULL;
    size_t line_size = 0;

    memset(machine, 0, sizeof(Machine));
    machine->reject = -1;

    while(getline(&line, &line_size, file) != -1){

        // take information from the file and put into the machine
        int success = read_line(line, machine);

        // handle errors when reading the descrition
        if (success != 0){
            free(line);
            return -1;
        }
    }

    free(line);

    return 0;
}