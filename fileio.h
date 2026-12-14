#ifndef FILEIO_H
#define FILEIO_H

#include "topic.h"

// Saves the plan to a text file.
void savePlanToFile(const char *filename, const char *subject, int totalTime, struct Topic *topics, int count);

// Load plan from file.
int loadLastSession(const char *filename, struct Topic *topics, int maxTopics, int *sessions);

// Count how many training examples (pairs of sessions) the file holds.
int countTrainingExamples(const char *filename);

#endif