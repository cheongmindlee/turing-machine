#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "machine.h"
#include "scheduler.h"

#define NUM_THREADS 4

typedef struct arguments {
    run_t* run;
    char** inputs;
    int num_inputs;
    int next_input;
    result_t* results;
} arguments_t;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void* thread_func(void* argument) {
    arguments_t* args = (arguments_t*)argument;

    while(true){
        // lock so other threads don't and grab the next input at the same time
        pthread_mutex_lock(&lock);

        // check if any inputs exist and break if none do
        if (args->next_input >= args->num_inputs){
            pthread_mutex_unlock(&lock);
            break;
        }

        // grab next input 
        int index = args->next_input;
        args->next_input++;

        pthread_mutex_unlock(&lock);

        // Run the machines on the input
        run_input(args->run, args->inputs[index], &args->results[index]);
    }

    return NULL;
}

/*
 * Create threads to run machines on the input
*/
void create_threads(run_t* run, char** inputs, int num_inputs, result_t* results) {
    pthread_t threads[NUM_THREADS];

    arguments_t args;
    args.run = run;
    args.inputs = inputs;
    args.num_inputs = num_inputs;
    args.next_input = 0;
    args.results = results;

    int count = 0;

    for(int i = 0; i < NUM_THREADS && i < num_inputs; i++){

        // make sure it ran correctly
        if (pthread_create(&threads[i], NULL, thread_func, &args) != 0) {
            break;
        }

        count++;
    }

    // wait for the threads to end
    for(int i = 0; i < count; i++){
        pthread_join(threads[i], NULL);
    }
}