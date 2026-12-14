#include <stdio.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include "topic.h"
#include "fileio.h"
#include "ui.h"

void savePlanToFile(const char *filename, const char *subject, int totalTime, struct Topic *topics, int count){
    FILE *fptr;
    fptr = fopen(filename, "a"); 

    if (fptr == NULL){
        char err[200];
        snprintf(err, sizeof err, "Could not save to '%s'!", filename);
        uiMessage("ERROR", err);
        return;
    }

    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    fprintf(fptr, "=============================\n");
    fprintf(fptr, "    SAVED STUDY PLAN: %s\n", subject);
    fprintf(fptr, "    Date: %04d-%02d-%02d Time: %02d:%02d\n", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min);
    fprintf(fptr, "=============================\n");
    fprintf(fptr, "Total Time available: %d min\n", totalTime);
    fprintf(fptr, "Number of Topics: %d\n\n", count);

    for (int i = 0; i < count; i++){
        fprintf(fptr, "Topic %d: %s\n", i + 1, topics[i].name);
        fprintf(fptr, " - Difficulty: %d/5\n", topics[i].difficulty);
        fprintf(fptr, " - Priority: %d/5\n", topics[i].priority);
        fprintf(fptr, " - Score: %d\n", topics[i].score);
        fprintf(fptr, " - Raw score: %d\n", topics[i].rawScore);
        fprintf(fptr, " - TIME ALLOCATED: %d min\n", topics[i].allocatedTime);
        fprintf(fptr, "--------------------\n");
    }

    fprintf(fptr, "\n\n");

    fclose(fptr);
    char ok[200];
    snprintf(ok, sizeof ok, " Plan saved successfully to '%s'", filename);
    uiMessage("SAVED", ok);
}

int loadLastSession(const char *filename, struct Topic *topics, int maxTopics, int *sessions)
{
    FILE *fptr = fopen(filename, "r");
    char line[200];
    char name[50];
    int count = 0;
    int sessionNo = 0;
    int n, value;

    if (sessions != NULL) *sessions = 0;
    if (fptr == NULL) return 0;

    while (fgets(line, sizeof(line), fptr) != NULL){
        if (strstr(line, "SAVED STUDY PLAN") != NULL){
            sessionNo++;
            count = 0;
            continue;
        }

        if (sscanf(line, "Topic %d: %49[^\n]", &n, name) == 2){
            if (count < maxTopics){
                strcpy(topics[count].name, name);
                topics[count].difficulty = 0;
                topics[count].priority = 0;
                topics[count].score = 0;
                topics[count].rawScore = -1;
                topics[count].allocatedTime = 0;
            }
            count++;
            continue;
        }

        if(count < 1 || count > maxTopics) continue;
        struct Topic *t = &topics[count - 1];

        if (sscanf(line, " - Difficulty: %d", &value) == 1)
            t->difficulty = value;
        else if (sscanf(line, " - Priority: %d", &value) == 1)
            t->priority = value;
        else if (sscanf(line, " - Score: %d", &value) == 1)
            t->score = value;
        else if (sscanf(line, " - Raw score: %d", &value) == 1)
            t->rawScore = value;
        else if (sscanf(line, " - TIME ALLOCATED: %d", &value) == 1)
            t->allocatedTime = value;
    }

    int loaded = (count > maxTopics)? maxTopics : count;
    for (int i = 0; i < loaded; i++){
        if (topics[i].rawScore < 0)
            topics[i].rawScore = topics[i].score;
    }

    fclose(fptr);

    if(sessions != NULL) *sessions = sessionNo;
    return (count > maxTopics)? maxTopics : count;
}

#define MAX_PAIR_TOPICS 20

// Returns 1 if two names are the same, ignoring capital letters.
static int sameNameIO(const char *a, const char *b){
    while (*a && *b){
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

// Matches each topic in 'before' with the same topic in 'after'.
// Prints every pair and returns how many pairs were usable.
static int pairSessions(const struct Topic *before, int beforeCount, const struct Topic *after, int afterCount){
    int pairs = 0;

    for (int i = 0; i < beforeCount; i++){
        for (int j = 0; j < afterCount; j++){
            if (!sameNameIO(before[i].name, after[j].name)) continue;

            // Skip old data that has no raw score.
            if (before[i].rawScore < 0 || after[j].rawScore < 0) break;

            printf("[DATA] %s: raw %d, difficulty %d, priority %d, %d min -> next raw %d\n",
                before[i].name, before[i].rawScore, before[i].difficulty, before[i].priority, before[i].allocatedTime, after[j].rawScore);
            pairs++;
            break;
        }
    }
    return pairs;
}

int countTrainingExamples(const char *filename){
    FILE *fptr = fopen(filename, "r");
    if (fptr == NULL) return 0;

    struct Topic before[MAX_PAIR_TOPICS]; // the finished sessions before.
    struct Topic now[MAX_PAIR_TOPICS]; // the session being read.
    int beforeCount = 0;
    int nowCount = 0;
    int haveBefore = 0;
    int haveNow = 0;
    int total = 0;

    char line[200];
    char name[50];
    int n, value;

    while (fgets(line, sizeof line, fptr) != NULL){
        if (strstr(line, "SAVED STUDY PLAN") != NULL){
            if (haveNow){
                int stored = (nowCount > MAX_PAIR_TOPICS) ? MAX_PAIR_TOPICS : nowCount;
                if (haveBefore)
                    total += pairSessions(before, beforeCount, now, stored);
                memcpy(before, now, sizeof now);
                beforeCount = stored;
                haveBefore = 1;
            }
            nowCount = 0;
            haveNow = 1;
            continue;
        }

        if (sscanf(line, "Topic %d: %49[^\n]", &n, name) == 2){
            if (nowCount < MAX_PAIR_TOPICS){
                strcpy(now[nowCount].name, name);
                now[nowCount].difficulty = 0;
                now[nowCount].priority = 0;
                now[nowCount].score = 0;
                now[nowCount].rawScore = -1;
                now[nowCount].allocatedTime = 0;
            }
            nowCount++;
            continue;
        }

        if (nowCount < 1 || nowCount > MAX_PAIR_TOPICS) continue;
        struct Topic *t = &now[nowCount - 1];

        if (sscanf(line, " - Difficulty: %d", &value) == 1)
            t->difficulty = value;
        else if (sscanf(line, " - Priority: %d", &value) == 1)
            t->priority = value;
        else if (sscanf(line, " - Score: %d", &value) == 1)
            t->score = value;
        else if (sscanf(line, " - Raw score: %d", &value) == 1)
            t->rawScore = value;
        else if (sscanf(line, " - TIME ALLOCATED: %d", &value) == 1)
            t->allocatedTime = value;
    }

    // The last session in the file has not been paired yet.
    if (haveNow && haveBefore){
        int stored = (nowCount > MAX_PAIR_TOPICS) ? MAX_PAIR_TOPICS : nowCount;
        total += pairSessions(before, beforeCount, now, stored);
    }

    fclose(fptr);
    return total;
    
}
