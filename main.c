#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "translator.h"
#include "threads.h"

#define MAX_LENGTH 20
#define MAX_INPUT ((1 << (MAX_LENGTH + 1)) - 1)
#define OUTPUT_FILE "results.txt"
/*
 * Generate all binary strings up to a certain length using the division agorithm
*/
int generate_inputs(int max_length, char carrier[MAX_INPUT][MAX_LENGTH + 1], char** inputs){
    int count = 0;
    int num_strings = 1;
    for (int i = 0; i <= max_length; i++) {
        for(int j = 0; j < num_strings; j++){

            int num = j;

            for(int k = i -1; k >= 0; k--){
                carrier[count][k] = '0' + (num % 2);
                num /= 2;
            }

            carrier[count][i] = '\0';
            inputs[count] = carrier[count];
            count++;
        }

        num_strings*=2;
    }

    return count;
}

int main(int argc, char** argv){
    if(argc < 4){
        fprintf(stderr, "%s rr|fifo INPUT|-all N M1.tm M2.tm...", argv[0]);
        return -1;
    }

    run_t run;

    run.max_steps = 100000; // just something arbitraily large for now

    // find the scheulding policy
    if(strcmp(argv[1], "rr") == 0){
        run.policy = ROUND_ROBIN;
    } else if (strcmp(argv[1], "fifo") == 0) {
        run.policy = FIFO;
    } else {
        fprintf(stderr, "Choose a valid scheduling policy: rr or fifo");
        return -1;
    }
    
    static char storage[MAX_INPUT][MAX_LENGTH + 1];
    static char* inputs[MAX_INPUT];
    static result_t results[MAX_INPUT];

    // assume this for single input
    int num_inputs = 1;
    int file_ind = 3;

    //check to see whether single or all inputs
    if (strcmp(argv[2], "-all") == 0) {
        int length;
        
        if (sscanf(argv[3], "%9d", &length) != 1 || length < 0 || length > MAX_LENGTH) {
            fprintf(stderr, "Select a length between 0 and 20");
            return -1;
        }

        num_inputs = generate_inputs(length, storage, inputs);
        // the first file is not pushed back one
        file_ind = 4;

    } else {
        inputs[0] = argv[2];
    }

    Machine machines[2]; // just hard coded 2 for now
    run.num_machines =  argc - file_ind;

    if(run.num_machines > 2 || run.num_machines < 1){
        fprintf(stderr, "Only one or two machines are supported at this moment sorry for the inconvenience");
        return -1;
    }

    // set the machines into our 
    run.machines = machines;
    if(run.num_machines == 1){
        run.operation = SINGLE;
    } else {
        run.operation = UNION; // haven't had the time to support concatenation
    }

    // for each machine read the file
    for(int i = 0; i < run.num_machines; i++){

        char* path = argv[file_ind + i];

        FILE* file = fopen(path, "r");

        if(file == NULL){
            fprintf(stderr, "This file does not exist or could not be opened %s", path);
            return -1;
        }

        // get the machine description and store it
        read_tm(file, &machines[i]);

        fclose(file);
    }

    // run a single input or creat threads to run multiple many computations on multiple inputs
    if(num_inputs == 1){
        run_input(&run, inputs[0], &results[0]);
    } else {
        create_threads(&run, inputs, num_inputs, results);
    }

    // write the computation results to a file instead of the terminal
    FILE* output = fopen(OUTPUT_FILE, "w");
    if (output == NULL) {
        fprintf(stderr, "Could not open %s for writing\n", OUTPUT_FILE);
        return -1;
    }

    for(int i = 0; i <num_inputs; i++){
        fprintf(output, "%s   ", inputs[i]);

        if(results[i].status == ACCEPT){
            fprintf(output, "ACCEPTED");
        } else if (results[i].status == REJECT) {
            fprintf(output, "REJECTED");
        } else if (results[i].status == LOOPING) {
            fprintf(output, "LOOPING");
        }

        fprintf(output, "   steps=%ld\n", results[i].steps);
    }

    fclose(output);
    printf("Wrote %d result(s) to %s\n", num_inputs, OUTPUT_FILE);

    return 0;
}