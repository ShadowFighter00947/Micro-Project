#include <stdio.h>
#include <stdlib.h>

#define NUM_ROWS 200 // How many fake examples to create.

// Returns a random whole number from low to high (both included).
static int randomBetween(int low, int high){
    return low + rand() % (high - low + 1);
}

// The made-up "world": what score a student gets next time.
static int simulateNextScore(int prevScore, int difficulty, int minutes){
    float gap = 100 - prevScore; // How much there is left to learn.
    float fractionLearned = (float)minutes / (minutes + 30.0f * difficulty);
    float noise = (float)randomBetween(-5, 5); // Luck, mood, a bad day.

    float next = prevScore + gap * fractionLearned * 0.8f + noise;

    if (next < 0) next = 0;
    if (next > 100) next = 100;
    return (int)(next + 0.5f);
}

int main(void){
    FILE *fptr = fopen("training.csv", "w");
    if (fptr == NULL){
        printf("Could not create training.csv\n");
        return 1;
    }

    srand(42); //Same seed = same fake data every run.

    fprintf(fptr, "prevScore,difficulty,priority,minutes,nextScore\n");

    for (int i = 0; i < NUM_ROWS; i++){
        int prevScore = randomBetween(20, 99);
        int difficulty = randomBetween(1, 5);
        int priority = randomBetween(1, 5);
        int minutes = randomBetween(5, 120);
        int nextScore = simulateNextScore(prevScore, difficulty, minutes);

        fprintf(fptr, "%d,%d,%d,%d,%d\n", prevScore, difficulty, priority, minutes, nextScore);
    }

    fclose(fptr);
    printf("Wrote %d fake examples to training.csv\n", NUM_ROWS);
    return 0;
}