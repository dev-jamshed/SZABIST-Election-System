/*
 * Project 15: SZABIST Election Management System
 * Simple & Clean C Implementation (No structs; uses functions, arrays,
 * ordinary pointers, file I/O, simple string parsing, and input validation)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX_POSITIONS 20
#define MAX_CANDIDATES 100
#define MAX_VOTERS 500
#define MAX_STR 64
#define MAX_DEPT 48
#define MAX_PIN 16
#define MAX_LINE 256
#define MAX_TEXT 160

#define FILE_POSITIONS "positions.txt"
#define FILE_CANDIDATES "candidates.txt"
#define FILE_VOTERS "voters.txt"
#define FILE_VOTES_RAW "votes_raw.txt"
#define FILE_VOTES_RUNOFF "votes_runoff.txt"
#define FILE_RESULTS "results.txt"
#define FILE_SUMMARY "summary.txt"
#define FILE_TURNOUT_HISTORY "turnout_history.txt"
#define FILE_STATE "election_state.txt"

#define STATE_NOT_STARTED 0
#define STATE_ACTIVE 1
#define STATE_CLOSED 2

/* Parallel arrays for Positions */
char positions[MAX_POSITIONS][MAX_STR];
int posCount = 0;

/* Parallel arrays for Candidates */
char candPos[MAX_CANDIDATES][MAX_STR];
char candID[MAX_CANDIDATES][MAX_STR];
char candName[MAX_CANDIDATES][MAX_STR];
char candDept[MAX_CANDIDATES][MAX_DEPT];
int candVotes[MAX_CANDIDATES];
int candRunoffVotes[MAX_CANDIDATES];
int candIsTied[MAX_CANDIDATES];
int candCount = 0;

/* Parallel arrays for Voters */
char voterID[MAX_VOTERS][MAX_STR];
char voterName[MAX_VOTERS][MAX_STR];
char voterPin[MAX_VOTERS][MAX_PIN];
int voterHasVoted[MAX_VOTERS];
int voterFailedAttempts[MAX_VOTERS];
int voterLocked[MAX_VOTERS];
int voterCount = 0;

/* Per-position tallies */
int posValidVotes[MAX_POSITIONS];
int posSkips[MAX_POSITIONS];
int posTied[MAX_POSITIONS];

/* Persisted election state */
int electionState = STATE_NOT_STARTED;
int turnoutRecorded = 0;

/* ---------------- Function Prototypes ---------------- */

void trimWhitespace(char *s);
int equalsIgnoreCase(const char *a, const char *b);
int isValidTextField(const char *s);
int isValidPin(const char *pin);
int splitCsvLine(const char *line, char fields[][MAX_STR], int maxFields);
void readLine(const char *prompt, char *buf, int size);
int readIntInRange(const char *prompt, int minVal, int maxVal);
void getTimestamp(char *outBuf, int bufSize, int dateOnly);

int replaceWithTemp(const char *tempPath, const char *targetPath);
void loadAllData(void);
void loadPositions(void);
int savePositions(void);
void loadCandidates(void);
int saveCandidates(void);
void loadVoters(void);
int saveVoters(void);
void loadElectionState(void);
int saveElectionState(void);

int findPositionIndex(const char *posName);
int findCandidateIndex(const char *posName, const char *cid);
int findVoterIndex(const char *sid);
int countCandidatesForPosition(int posIdx);

void buildProfileFilename(const char *pos, const char *cid, char *outFile, int outSize);
void createCandidateProfile(int candIdx, const char *manifesto);
void viewCandidateProfiles(void);

void positionsMenu(void);
void candidatesMenu(void);
void votersMenu(void);
void startVoting(void);
void closeVoting(void);
int authenticateVoter(int *outVoterIdx);
void castVote(void);

void tallyVotes(int *outVoted, int *outValid, int *outSkips);
int hasVotedRunoff(const char *sid, const char *posName);
void conductRunoffVoting(void);
void showResultsAndSummary(void);
void appendTurnoutHistory(void);
void viewTurnoutHistory(void);
const char *stateName(int state);

/* ---------------- Main Menu ---------------- */

int main(void) {
    int choice;

    loadAllData();

    do {
        printf("\n====================================================\n");
        printf("       SZABIST ELECTION MANAGEMENT SYSTEM\n");
        printf("====================================================\n");
        printf("Status: %s\n", stateName(electionState));
        printf("Positions: %d | Candidates: %d | Voters: %d\n",
               posCount, candCount, voterCount);
        printf("----------------------------------------------------\n");
        printf(" 1. Positions (Add / View)\n");
        printf(" 2. Candidates (Register / View / Delete)\n");
        printf(" 3. Voters (Register / View)\n");
        printf(" 4. Start Voting\n");
        printf(" 5. Close Voting\n");
        printf(" 6. Cast Vote (Voter Login & Ballot)\n");
        printf(" 7. View Candidate Profiles\n");
        printf(" 8. View Results & Summary\n");
        printf(" 9. Conduct Run-Off Voting (For Ties)\n");
        printf("10. View Turnout History\n");
        printf(" 0. Exit\n");
        printf("----------------------------------------------------\n");

        choice = readIntInRange("Enter your choice: ", 0, 10);

        switch (choice) {
            case 1:
                positionsMenu();
                break;
            case 2:
                candidatesMenu();
                break;
            case 3:
                votersMenu();
                break;
            case 4:
                startVoting();
                break;
            case 5:
                closeVoting();
                break;
            case 6:
                castVote();
                break;
            case 7:
                viewCandidateProfiles();
                break;
            case 8:
                showResultsAndSummary();
                break;
            case 9:
                conductRunoffVoting();
                break;
            case 10:
                viewTurnoutHistory();
                break;
            case 0:
                printf("\nGoodbye!\n");
                break;
        }
    } while (choice != 0);

    return 0;
}

/* ---------------- String & Input Utilities ---------------- */

void trimWhitespace(char *s) {
    size_t start = 0;
    size_t len = strlen(s);
    size_t i;

    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || isspace((unsigned char)s[len - 1]))) {
        len--;
    }
    s[len] = '\0';

    while (start < len && isspace((unsigned char)s[start])) {
        start++;
    }
    if (start > 0) {
        for (i = 0; i < len - start; i++) {
            s[i] = s[start + i];
        }
        s[len - start] = '\0';
    }
}

int equalsIgnoreCase(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }
    return (a[i] == '\0' && b[i] == '\0');
}

int isValidTextField(const char *s) {
    size_t i;
    if (strlen(s) == 0) {
        return 0;
    }
    for (i = 0; s[i] != '\0'; i++) {
        if (s[i] == ',') {
            return 0;
        }
    }
    return 1;
}

int isValidPin(const char *pin) {
    size_t len = strlen(pin);
    size_t i;
    if (len < 4 || len > 6) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (!isdigit((unsigned char)pin[i])) {
            return 0;
        }
    }
    return 1;
}

int splitCsvLine(const char *line, char fields[][MAX_STR], int maxFields) {
    int count = 0;
    int fIdx = 0;
    size_t i;
    size_t len = strlen(line);

    if (maxFields <= 0) {
        return 0;
    }
    fields[0][0] = '\0';

    for (i = 0; i <= len; i++) {
        char ch = line[i];
        if (ch == ',' || ch == '\0' || ch == '\n' || ch == '\r') {
            fields[count][fIdx] = '\0';
            trimWhitespace(fields[count]);
            count++;
            if (ch == '\0' || ch == '\n' || ch == '\r' || count >= maxFields) {
                break;
            }
            fIdx = 0;
            fields[count][0] = '\0';
        } else if (fIdx < MAX_STR - 1) {
            fields[count][fIdx++] = ch;
        }
    }
    return count;
}

void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    if (strchr(buf, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    trimWhitespace(buf);
}

int readIntInRange(const char *prompt, int minVal, int maxVal) {
    char buf[MAX_LINE];
    char *endPtr;
    long val;

    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (strlen(buf) == 0) {
            printf("Please enter a number (%d - %d).\n", minVal, maxVal);
            continue;
        }
        val = strtol(buf, &endPtr, 10);
        while (*endPtr != '\0' && isspace((unsigned char)*endPtr)) {
            endPtr++;
        }
        if (*endPtr != '\0' || val < minVal || val > maxVal) {
            printf("Invalid input. Enter a number between %d and %d.\n", minVal, maxVal);
            continue;
        }
        return (int)val;
    }
}

void getTimestamp(char *outBuf, int bufSize, int dateOnly) {
    time_t now = time(NULL);
    char *raw = ctime(&now);
    char wday[8], monStr[8], timeStr[16];
    int day = 1, year = 2026, month = 1, i;
    const char *months[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };

    if (raw != NULL && sscanf(raw, "%7s %7s %d %15s %d", wday, monStr, &day, timeStr, &year) == 5) {
        for (i = 0; i < 12; i++) {
            if (equalsIgnoreCase(monStr, months[i])) {
                month = i + 1;
                break;
            }
        }
        if (dateOnly) {
            snprintf(outBuf, bufSize, "%04d-%02d-%02d", year, month, day);
        } else {
            snprintf(outBuf, bufSize, "%04d-%02d-%02d %s", year, month, day, timeStr);
        }
    } else {
        snprintf(outBuf, bufSize, "%ld", (long)now);
    }
}

/* ---------------- File Loading & Temp-File Saving ---------------- */

int replaceWithTemp(const char *tempPath, const char *targetPath) {
    FILE *check = fopen(targetPath, "r");
    if (check != NULL) {
        fclose(check);
        if (remove(targetPath) != 0) {
            printf("Error: Could not update %s.\n", targetPath);
            return 0;
        }
    }
    if (rename(tempPath, targetPath) != 0) {
        printf("Error: Could not save %s.\n", targetPath);
        return 0;
    }
    return 1;
}

void loadPositions(void) {
    FILE *fp = fopen(FILE_POSITIONS, "r");
    char line[MAX_LINE];
    posCount = 0;
    if (fp == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL && posCount < MAX_POSITIONS) {
        trimWhitespace(line);
        if (isValidTextField(line) && findPositionIndex(line) == -1) {
            strcpy(positions[posCount], line);
            posCount++;
        }
    }
    fclose(fp);
}

int savePositions(void) {
    const char *tempFile = "temp_positions.txt";
    FILE *fp = fopen(tempFile, "w");
    int i;
    if (fp == NULL) {
        return 0;
    }
    for (i = 0; i < posCount; i++) {
        fprintf(fp, "%s\n", positions[i]);
    }
    fclose(fp);
    return replaceWithTemp(tempFile, FILE_POSITIONS);
}

void loadCandidates(void) {
    FILE *fp = fopen(FILE_CANDIDATES, "r");
    char line[MAX_LINE];
    char fields[4][MAX_STR];
    candCount = 0;
    if (fp == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL && candCount < MAX_CANDIDATES) {
        trimWhitespace(line);
        if (strlen(line) > 0 && splitCsvLine(line, fields, 4) == 4) {
            if (strlen(fields[0]) > 0 && strlen(fields[1]) > 0 &&
                strlen(fields[2]) > 0 && strlen(fields[3]) > 0) {
                strcpy(candPos[candCount], fields[0]);
                strcpy(candID[candCount], fields[1]);
                strcpy(candName[candCount], fields[2]);
                strncpy(candDept[candCount], fields[3], MAX_DEPT - 1);
                candDept[candCount][MAX_DEPT - 1] = '\0';
                candCount++;
            }
        }
    }
    fclose(fp);
}

int saveCandidates(void) {
    const char *tempFile = "temp_candidates.txt";
    FILE *fp = fopen(tempFile, "w");
    int i;
    if (fp == NULL) {
        return 0;
    }
    for (i = 0; i < candCount; i++) {
        fprintf(fp, "%s,%s,%s,%s\n", candPos[i], candID[i], candName[i], candDept[i]);
    }
    fclose(fp);
    return replaceWithTemp(tempFile, FILE_CANDIDATES);
}

void loadVoters(void) {
    FILE *fp = fopen(FILE_VOTERS, "r");
    char line[MAX_LINE];
    char fields[4][MAX_STR];
    voterCount = 0;
    if (fp == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL && voterCount < MAX_VOTERS) {
        int n;
        trimWhitespace(line);
        if (strlen(line) == 0) {
            continue;
        }
        n = splitCsvLine(line, fields, 4);
        if (n == 4 && strlen(fields[0]) > 0 && strlen(fields[1]) > 0 && isValidPin(fields[2])) {
            strcpy(voterID[voterCount], fields[0]);
            strcpy(voterName[voterCount], fields[1]);
            strcpy(voterPin[voterCount], fields[2]);
            voterHasVoted[voterCount] = (atoi(fields[3]) != 0) ? 1 : 0;
            voterFailedAttempts[voterCount] = 0;
            voterLocked[voterCount] = 0;
            voterCount++;
        } else if (n == 3 && strlen(fields[0]) > 0 && isValidPin(fields[1])) {
            strcpy(voterID[voterCount], fields[0]);
            strcpy(voterName[voterCount], "N/A");
            strcpy(voterPin[voterCount], fields[1]);
            voterHasVoted[voterCount] = (atoi(fields[2]) != 0) ? 1 : 0;
            voterFailedAttempts[voterCount] = 0;
            voterLocked[voterCount] = 0;
            voterCount++;
        }
    }
    fclose(fp);
}

int saveVoters(void) {
    const char *tempFile = "temp_voters.txt";
    FILE *fp = fopen(tempFile, "w");
    int i;
    if (fp == NULL) {
        return 0;
    }
    for (i = 0; i < voterCount; i++) {
        fprintf(fp, "%s,%s,%s,%d\n", voterID[i], voterName[i], voterPin[i], voterHasVoted[i]);
    }
    fclose(fp);
    return replaceWithTemp(tempFile, FILE_VOTERS);
}

void loadElectionState(void) {
    FILE *fp = fopen(FILE_STATE, "r");
    char line[MAX_LINE];
    char fields[2][MAX_STR];
    electionState = STATE_NOT_STARTED;
    turnoutRecorded = 0;
    if (fp == NULL) {
        return;
    }
    if (fgets(line, sizeof(line), fp) != NULL && splitCsvLine(line, fields, 2) == 2) {
        int st = atoi(fields[0]);
        if (st >= STATE_NOT_STARTED && st <= STATE_CLOSED) {
            electionState = st;
        }
        turnoutRecorded = (atoi(fields[1]) != 0) ? 1 : 0;
    }
    fclose(fp);
}

int saveElectionState(void) {
    const char *tempFile = "temp_state.txt";
    FILE *fp = fopen(tempFile, "w");
    if (fp == NULL) {
        return 0;
    }
    fprintf(fp, "%d,%d\n", electionState, turnoutRecorded);
    fclose(fp);
    return replaceWithTemp(tempFile, FILE_STATE);
}

void loadAllData(void) {
    loadPositions();
    loadCandidates();
    loadVoters();
    loadElectionState();
}

/* ---------------- Lookup Helpers ---------------- */

int findPositionIndex(const char *posName) {
    int i;
    for (i = 0; i < posCount; i++) {
        if (equalsIgnoreCase(positions[i], posName)) {
            return i;
        }
    }
    return -1;
}

int findCandidateIndex(const char *posName, const char *cid) {
    int i;
    for (i = 0; i < candCount; i++) {
        if (equalsIgnoreCase(candPos[i], posName) && equalsIgnoreCase(candID[i], cid)) {
            return i;
        }
    }
    return -1;
}

int findVoterIndex(const char *sid) {
    int i;
    for (i = 0; i < voterCount; i++) {
        if (equalsIgnoreCase(voterID[i], sid)) {
            return i;
        }
    }
    return -1;
}

int countCandidatesForPosition(int posIdx) {
    int i, count = 0;
    for (i = 0; i < candCount; i++) {
        if (equalsIgnoreCase(candPos[i], positions[posIdx])) {
            count++;
        }
    }
    return count;
}

/* ---------------- Candidate Profiles ---------------- */

void buildProfileFilename(const char *pos, const char *cid, char *outFile, int outSize) {
    char safePos[MAX_STR], safeID[MAX_STR];
    int i, j = 0;

    for (i = 0; pos[i] != '\0' && j < MAX_STR - 1; i++) {
        safePos[j++] = isalnum((unsigned char)pos[i]) ? pos[i] : '_';
    }
    safePos[j] = '\0';

    j = 0;
    for (i = 0; cid[i] != '\0' && j < MAX_STR - 1; i++) {
        safeID[j++] = isalnum((unsigned char)cid[i]) ? cid[i] : '_';
    }
    safeID[j] = '\0';

    snprintf(outFile, outSize, "profile_%s_%s.txt", safePos, safeID);
}

void createCandidateProfile(int candIdx, const char *manifesto) {
    char filename[160];
    const char *tempFile = "temp_profile.txt";
    FILE *fp;

    buildProfileFilename(candPos[candIdx], candID[candIdx], filename, sizeof(filename));
    fp = fopen(tempFile, "w");
    if (fp == NULL) {
        return;
    }
    fprintf(fp, "=== SZABIST CANDIDATE PROFILE ===\n");
    fprintf(fp, "Position   : %s\n", candPos[candIdx]);
    fprintf(fp, "CandidateID: %s\n", candID[candIdx]);
    fprintf(fp, "Name       : %s\n", candName[candIdx]);
    fprintf(fp, "Department : %s\n", candDept[candIdx]);
    fprintf(fp, "Manifesto  : %s\n", manifesto);
    fclose(fp);
    replaceWithTemp(tempFile, filename);
}

void viewCandidateProfiles(void) {
    int i;
    char filename[160];
    char line[MAX_LINE];
    FILE *fp;

    if (candCount == 0) {
        printf("\nNo candidates registered yet.\n");
        return;
    }

    printf("\n=== CANDIDATE PROFILES ===\n");
    for (i = 0; i < candCount; i++) {
        buildProfileFilename(candPos[i], candID[i], filename, sizeof(filename));
        fp = fopen(filename, "r");
        if (fp != NULL) {
            printf("\n");
            while (fgets(line, sizeof(line), fp) != NULL) {
                printf("%s", line);
            }
            fclose(fp);
        } else {
            printf("\n[%s] %s (%s) - %s\n", candID[i], candName[i], candDept[i], candPos[i]);
        }
    }
}

/* ---------------- Positions, Candidates & Voters ---------------- */

void positionsMenu(void) {
    int choice;
    char posName[MAX_STR];
    int i;

    do {
        printf("\n--- Positions ---\n");
        printf("1. Add Position\n");
        printf("2. View Positions\n");
        printf("0. Back to Main Menu\n");
        choice = readIntInRange("Enter choice: ", 0, 2);

        if (choice == 1) {
            if (electionState == STATE_ACTIVE) {
                printf("Denied: Cannot add positions while voting is active.\n");
                continue;
            }
            if (posCount >= MAX_POSITIONS) {
                printf("Position limit reached.\n");
                continue;
            }
            readLine("Enter position name (no commas): ", posName, sizeof(posName));
            if (!isValidTextField(posName)) {
                printf("Error: Position name cannot be empty or contain commas.\n");
            } else if (findPositionIndex(posName) != -1) {
                printf("Error: Position '%s' already exists.\n", posName);
            } else {
                strcpy(positions[posCount], posName);
                posCount++;
                if (savePositions()) {
                    printf("Position '%s' saved to %s.\n", posName, FILE_POSITIONS);
                }
            }
        } else if (choice == 2) {
            if (posCount == 0) {
                printf("No positions added yet.\n");
            } else {
                printf("\n--- Registered Positions ---\n");
                for (i = 0; i < posCount; i++) {
                    printf("%d. %s (%d candidate(s))\n", i + 1, positions[i], countCandidatesForPosition(i));
                }
            }
        }
    } while (choice != 0);
}

void candidatesMenu(void) {
    int choice, i, posChoice, posIdx, delChoice, idx;
    char cid[MAX_STR], cname[MAX_STR], dept[MAX_DEPT], manifesto[MAX_TEXT], profileFile[160];

    do {
        printf("\n--- Candidates ---\n");
        printf("1. Register Candidate\n");
        printf("2. View Candidates\n");
        printf("3. Delete Candidate\n");
        printf("0. Back to Main Menu\n");
        choice = readIntInRange("Enter choice: ", 0, 3);

        if (choice == 1) {
            if (electionState == STATE_ACTIVE) {
                printf("Denied: Cannot register candidates while voting is active.\n");
                continue;
            }
            if (posCount == 0) {
                printf("Please add a position first (Option 1 in Main Menu).\n");
                continue;
            }
            if (candCount >= MAX_CANDIDATES) {
                printf("Candidate limit reached.\n");
                continue;
            }

            printf("\nSelect Position:\n");
            for (i = 0; i < posCount; i++) {
                printf("  %d. %s\n", i + 1, positions[i]);
            }
            posChoice = readIntInRange("Position number (0 to cancel): ", 0, posCount);
            if (posChoice == 0) {
                continue;
            }
            posIdx = posChoice - 1;

            readLine("Candidate ID (unique in this position): ", cid, sizeof(cid));
            if (!isValidTextField(cid)) {
                printf("Error: Candidate ID cannot be empty or contain commas.\n");
                continue;
            }
            if (findCandidateIndex(positions[posIdx], cid) != -1) {
                printf("Error: Candidate ID '%s' already exists for '%s'.\n", cid, positions[posIdx]);
                continue;
            }

            readLine("Candidate Name: ", cname, sizeof(cname));
            if (!isValidTextField(cname)) {
                printf("Error: Candidate Name cannot be empty or contain commas.\n");
                continue;
            }

            readLine("Department (e.g., BSCS, BBA): ", dept, sizeof(dept));
            if (!isValidTextField(dept)) {
                printf("Error: Department cannot be empty or contain commas.\n");
                continue;
            }

            readLine("Short Manifesto/Bio (or press Enter for default): ", manifesto, sizeof(manifesto));
            if (strlen(manifesto) == 0) {
                strcpy(manifesto, "Committed to serving SZABIST students.");
            }

            strcpy(candPos[candCount], positions[posIdx]);
            strcpy(candID[candCount], cid);
            strcpy(candName[candCount], cname);
            strcpy(candDept[candCount], dept);
            candCount++;

            if (saveCandidates()) {
                createCandidateProfile(candCount - 1, manifesto);
                printf("Candidate '%s' registered and profile file created.\n", cname);
            }
        } else if (choice == 2) {
            if (candCount == 0) {
                printf("No candidates registered.\n");
            } else {
                printf("\n%-4s | %-18s | %-8s | %-20s | %-12s\n",
                       "No.", "Position", "ID", "Name", "Department");
                printf("------------------------------------------------------------------------\n");
                for (i = 0; i < candCount; i++) {
                    printf("%-4d | %-18s | %-8s | %-20s | %-12s\n",
                           i + 1, candPos[i], candID[i], candName[i], candDept[i]);
                }
            }
        } else if (choice == 3) {
            if (electionState == STATE_ACTIVE) {
                printf("DENIED: Cannot delete candidates while voting is active!\n");
                continue;
            }
            if (candCount == 0) {
                printf("No candidates to delete.\n");
                continue;
            }
            for (i = 0; i < candCount; i++) {
                printf("  %d. [%s] %s - %s\n", i + 1, candID[i], candName[i], candPos[i]);
            }
            delChoice = readIntInRange("Enter candidate number to delete (0 to cancel): ", 0, candCount);
            if (delChoice == 0) {
                continue;
            }
            idx = delChoice - 1;
            buildProfileFilename(candPos[idx], candID[idx], profileFile, sizeof(profileFile));
            remove(profileFile);

            for (i = idx; i < candCount - 1; i++) {
                strcpy(candPos[i], candPos[i + 1]);
                strcpy(candID[i], candID[i + 1]);
                strcpy(candName[i], candName[i + 1]);
                strcpy(candDept[i], candDept[i + 1]);
            }
            candCount--;
            if (saveCandidates()) {
                printf("Candidate deleted.\n");
            }
        }
    } while (choice != 0);
}

void votersMenu(void) {
    int choice, i;
    char sid[MAX_STR], vname[MAX_STR], pin[MAX_PIN];

    do {
        printf("\n--- Voters (Simulated Only) ---\n");
        printf("1. Register Voter\n");
        printf("2. View Voters\n");
        printf("0. Back to Main Menu\n");
        choice = readIntInRange("Enter choice: ", 0, 2);

        if (choice == 1) {
            if (voterCount >= MAX_VOTERS) {
                printf("Voter limit reached.\n");
                continue;
            }
            readLine("Enter Simulated Student ID: ", sid, sizeof(sid));
            if (!isValidTextField(sid)) {
                printf("Error: Student ID cannot be empty or contain commas.\n");
                continue;
            }
            if (findVoterIndex(sid) != -1) {
                printf("Error: Student ID '%s' is already registered.\n", sid);
                continue;
            }
            readLine("Enter Voter Name (no commas): ", vname, sizeof(vname));
            if (!isValidTextField(vname)) {
                printf("Error: Voter Name cannot be empty or contain commas.\n");
                continue;
            }
            readLine("Enter 4-6 digit numeric PIN: ", pin, sizeof(pin));
            if (!isValidPin(pin)) {
                printf("Error: PIN must be numeric and 4 to 6 digits.\n");
                continue;
            }

            strcpy(voterID[voterCount], sid);
            strcpy(voterName[voterCount], vname);
            strcpy(voterPin[voterCount], pin);
            voterHasVoted[voterCount] = 0;
            voterFailedAttempts[voterCount] = 0;
            voterLocked[voterCount] = 0;
            voterCount++;

            if (saveVoters()) {
                printf("Voter '%s' (%s) registered (hasVotedFlag = 0).\n", vname, sid);
            }
        } else if (choice == 2) {
            if (voterCount == 0) {
                printf("No voters registered.\n");
            } else {
                printf("\n%-4s | %-15s | %-20s | %-10s | %-10s\n",
                       "No.", "Student ID", "Name", "Has Voted", "Session");
                printf("------------------------------------------------------------------------\n");
                for (i = 0; i < voterCount; i++) {
                    printf("%-4d | %-15s | %-20s | %-10s | %-10s\n",
                           i + 1,
                           voterID[i],
                           voterName[i],
                           voterHasVoted[i] ? "Yes (1)" : "No (0)",
                           voterLocked[i] ? "LOCKED" : "Active");
                }
            }
        }
    } while (choice != 0);
}

/* ---------------- Start / Close Election ---------------- */

const char *stateName(int state) {
    if (state == STATE_ACTIVE) {
        return "ACTIVE (Use Option 6 to Cast Vote)";
    } else if (state == STATE_CLOSED) {
        return "CLOSED";
    }
    return "NOT STARTED";
}

void startVoting(void) {
    int i, ok = 1, voteNow;

    if (electionState == STATE_ACTIVE) {
        printf("Voting is already ACTIVE!\n");
        voteNow = readIntInRange("Do you want to cast a vote now? (1 = Yes, 0 = Main Menu): ", 0, 1);
        if (voteNow == 1) {
            castVote();
        }
        return;
    }
    if (electionState == STATE_CLOSED) {
        printf("Voting is already CLOSED.\n");
        return;
    }
    if (posCount == 0 || candCount == 0) {
        printf("Cannot start: Please add at least 1 position and 1 candidate per position.\n");
        return;
    }
    for (i = 0; i < posCount; i++) {
        if (countCandidatesForPosition(i) == 0) {
            printf("Cannot start: Position '%s' has no candidates.\n", positions[i]);
            ok = 0;
        }
    }
    if (!ok) {
        return;
    }
    if (voterCount == 0) {
        printf("Cannot start: Please register at least 1 voter first.\n");
        return;
    }

    electionState = STATE_ACTIVE;
    turnoutRecorded = 0;
    if (saveElectionState()) {
        printf("Voting is now ACTIVE!\n");
        voteNow = readIntInRange("Do you want to cast a vote now? (1 = Yes, 0 = Main Menu): ", 0, 1);
        if (voteNow == 1) {
            castVote();
        }
    }
}

void closeVoting(void) {
    if (electionState != STATE_ACTIVE) {
        printf("Voting is not currently active.\n");
        return;
    }
    electionState = STATE_CLOSED;
    saveElectionState();
    printf("Voting is now CLOSED.\n");

    showResultsAndSummary();
    if (!turnoutRecorded) {
        appendTurnoutHistory();
        turnoutRecorded = 1;
        saveElectionState();
    }
}

/* ---------------- Authentication & Voting ---------------- */

int authenticateVoter(int *outVoterIdx) {
    char sid[MAX_STR], pin[MAX_PIN];
    int vIdx;

    readLine("Enter Student ID: ", sid, sizeof(sid));
    vIdx = findVoterIndex(sid);
    if (vIdx == -1) {
        printf("Denied: Student ID '%s' is not registered.\n", sid);
        return 0;
    }
    if (voterLocked[vIdx]) {
        printf("Denied: '%s' is LOCKED for this session (3 wrong PIN attempts).\n", voterID[vIdx]);
        return 0;
    }

    while (voterFailedAttempts[vIdx] < 3) {
        readLine("Enter PIN: ", pin, sizeof(pin));
        if (strcmp(pin, voterPin[vIdx]) == 0) {
            voterFailedAttempts[vIdx] = 0;
            *outVoterIdx = vIdx;
            return 1;
        }
        voterFailedAttempts[vIdx]++;
        if (voterFailedAttempts[vIdx] >= 3) {
            voterLocked[vIdx] = 1;
            printf("Wrong PIN 3 times. '%s' is LOCKED for this session.\n", voterID[vIdx]);
            return 0;
        }
        printf("Wrong PIN. Attempts left: %d\n", 3 - voterFailedAttempts[vIdx]);
    }
    return 0;
}

void castVote(void) {
    int vIdx = -1, seeProfiles, p, i, pick;
    char ballot[MAX_POSITIONS][MAX_STR];
    char ts[MAX_STR];
    FILE *fp;

    if (electionState != STATE_ACTIVE) {
        printf("Voting is not active! First choose Option 4 (Start Voting) from the Main Menu.\n");
        return;
    }
    if (!authenticateVoter(&vIdx)) {
        return;
    }
    if (voterHasVoted[vIdx] == 1) {
        printf("Denied: Voter '%s' has already voted.\n", voterID[vIdx]);
        return;
    }

    printf("\nWelcome, %s (%s)!\n", voterName[vIdx], voterID[vIdx]);
    seeProfiles = readIntInRange("View candidate profiles before voting? (1 = Yes, 0 = No): ", 0, 1);
    if (seeProfiles == 1) {
        viewCandidateProfiles();
    }

    for (p = 0; p < posCount; p++) {
        int localIdx[MAX_CANDIDATES];
        int localCount = 0;

        printf("\n--- Position: %s ---\n", positions[p]);
        printf("  0. SKIP\n");
        for (i = 0; i < candCount; i++) {
            if (equalsIgnoreCase(candPos[i], positions[p])) {
                localIdx[localCount] = i;
                localCount++;
                printf("  %d. [%s] %s (%s)\n", localCount, candID[i], candName[i], candDept[i]);
            }
        }
        pick = readIntInRange("Select candidate number (or 0 to SKIP): ", 0, localCount);
        if (pick == 0) {
            strcpy(ballot[p], "SKIP");
        } else {
            strcpy(ballot[p], candID[localIdx[pick - 1]]);
        }
    }

    getTimestamp(ts, sizeof(ts), 0);
    fp = fopen(FILE_VOTES_RAW, "a");
    if (fp == NULL) {
        printf("Error: Could not open %s.\n", FILE_VOTES_RAW);
        return;
    }
    for (p = 0; p < posCount; p++) {
        fprintf(fp, "%s,%s,%s,%s\n", ts, voterID[vIdx], positions[p], ballot[p]);
    }
    fclose(fp);

    voterHasVoted[vIdx] = 1;
    if (saveVoters()) {
        printf("\nVote recorded in %s! Thank you for voting.\n", FILE_VOTES_RAW);
    }
}

/* ---------------- Results, Run-Off & Turnout History ---------------- */

void tallyVotes(int *outVoted, int *outValid, int *outSkips) {
    int i, p, voted = 0, valid = 0, skips = 0;
    FILE *fp;
    char line[MAX_LINE];
    char fields[4][MAX_STR];

    for (i = 0; i < candCount; i++) {
        candVotes[i] = 0;
        candRunoffVotes[i] = 0;
        candIsTied[i] = 0;
    }
    for (p = 0; p < posCount; p++) {
        posValidVotes[p] = 0;
        posSkips[p] = 0;
        posTied[p] = 0;
    }
    for (i = 0; i < voterCount; i++) {
        if (voterHasVoted[i] == 1) {
            voted++;
        }
    }

    fp = fopen(FILE_VOTES_RAW, "r");
    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp) != NULL) {
            trimWhitespace(line);
            if (strlen(line) > 0 && splitCsvLine(line, fields, 4) == 4) {
                int pIdx = findPositionIndex(fields[2]);
                if (pIdx != -1) {
                    if (equalsIgnoreCase(fields[3], "SKIP")) {
                        posSkips[pIdx]++;
                        skips++;
                    } else {
                        int cIdx = findCandidateIndex(positions[pIdx], fields[3]);
                        if (cIdx != -1) {
                            candVotes[cIdx]++;
                            posValidVotes[pIdx]++;
                            valid++;
                        }
                    }
                }
            }
        }
        fclose(fp);
    }

    fp = fopen(FILE_VOTES_RUNOFF, "r");
    if (fp != NULL) {
        while (fgets(line, sizeof(line), fp) != NULL) {
            trimWhitespace(line);
            if (strlen(line) > 0 && splitCsvLine(line, fields, 4) == 4) {
                int pIdx = findPositionIndex(fields[2]);
                if (pIdx != -1 && !equalsIgnoreCase(fields[3], "SKIP")) {
                    int cIdx = findCandidateIndex(positions[pIdx], fields[3]);
                    if (cIdx != -1) {
                        candRunoffVotes[cIdx]++;
                    }
                }
            }
        }
        fclose(fp);
    }

    for (p = 0; p < posCount; p++) {
        if (posValidVotes[p] > 0) {
            int maxV = -1, topCount = 0;
            for (i = 0; i < candCount; i++) {
                if (equalsIgnoreCase(candPos[i], positions[p]) && candVotes[i] > maxV) {
                    maxV = candVotes[i];
                }
            }
            for (i = 0; i < candCount; i++) {
                if (equalsIgnoreCase(candPos[i], positions[p]) && candVotes[i] == maxV) {
                    topCount++;
                }
            }
            if (topCount > 1) {
                posTied[p] = 1;
                for (i = 0; i < candCount; i++) {
                    if (equalsIgnoreCase(candPos[i], positions[p]) && candVotes[i] == maxV) {
                        candIsTied[i] = 1;
                    }
                }
            }
        }
    }

    *outVoted = voted;
    *outValid = valid;
    *outSkips = skips;
}

int hasVotedRunoff(const char *sid, const char *posName) {
    FILE *fp = fopen(FILE_VOTES_RUNOFF, "r");
    char line[MAX_LINE];
    char fields[4][MAX_STR];
    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        trimWhitespace(line);
        if (strlen(line) > 0 && splitCsvLine(line, fields, 4) == 4) {
            if (equalsIgnoreCase(fields[1], sid) && equalsIgnoreCase(fields[2], posName)) {
                fclose(fp);
                return 1;
            }
        }
    }
    fclose(fp);
    return 0;
}

void conductRunoffVoting(void) {
    int voted = 0, valid = 0, skips = 0, anyTied = 0, eligible = 0;
    int p, i, vIdx = -1;
    char ts[MAX_STR];
    FILE *fp;

    if (electionState != STATE_CLOSED) {
        printf("Please close voting first (Option 5) before run-off.\n");
        return;
    }

    tallyVotes(&voted, &valid, &skips);
    for (p = 0; p < posCount; p++) {
        if (posTied[p]) {
            anyTied = 1;
            break;
        }
    }
    if (!anyTied) {
        printf("No ties found. Run-off voting is not needed.\n");
        return;
    }

    printf("\n--- Run-Off Voting (Tied Positions Only) ---\n");
    if (!authenticateVoter(&vIdx)) {
        return;
    }

    for (p = 0; p < posCount; p++) {
        if (posTied[p] && !hasVotedRunoff(voterID[vIdx], positions[p])) {
            eligible++;
        }
    }
    if (eligible == 0) {
        printf("Denied: '%s' has already voted in all run-off positions.\n", voterID[vIdx]);
        return;
    }

    getTimestamp(ts, sizeof(ts), 0);
    fp = fopen(FILE_VOTES_RUNOFF, "a");
    if (fp == NULL) {
        return;
    }

    for (p = 0; p < posCount; p++) {
        int tiedIdx[MAX_CANDIDATES];
        int localCount = 0, pick;
        char choiceStr[MAX_STR];

        if (!posTied[p] || hasVotedRunoff(voterID[vIdx], positions[p])) {
            continue;
        }

        printf("\nRun-Off for %s:\n", positions[p]);
        printf("  0. SKIP\n");
        for (i = 0; i < candCount; i++) {
            if (equalsIgnoreCase(candPos[i], positions[p]) && candIsTied[i]) {
                tiedIdx[localCount] = i;
                localCount++;
                printf("  %d. [%s] %s (%s)\n", localCount, candID[i], candName[i], candDept[i]);
            }
        }
        pick = readIntInRange("Select tied candidate (or 0 to SKIP): ", 0, localCount);
        if (pick == 0) {
            strcpy(choiceStr, "SKIP");
        } else {
            strcpy(choiceStr, candID[tiedIdx[pick - 1]]);
        }
        fprintf(fp, "%s,%s,%s,%s\n", ts, voterID[vIdx], positions[p], choiceStr);
    }

    fclose(fp);
    printf("Run-off vote saved to %s.\n", FILE_VOTES_RUNOFF);
    showResultsAndSummary();
}

void showResultsAndSummary(void) {
    int voted = 0, valid = 0, skips = 0, p, i;
    double turnout = 0.0;
    int runoffResolved[MAX_POSITIONS];
    char ts[MAX_STR];
    FILE *resFp, *sumFp;

    for (p = 0; p < MAX_POSITIONS; p++) {
        runoffResolved[p] = 0;
    }

    tallyVotes(&voted, &valid, &skips);
    if (voterCount > 0) {
        turnout = ((double)voted / (double)voterCount) * 100.0;
    }
    getTimestamp(ts, sizeof(ts), 0);

    resFp = fopen("temp_results.txt", "w");
    sumFp = fopen("temp_summary.txt", "w");
    if (resFp == NULL || sumFp == NULL) {
        if (resFp != NULL) fclose(resFp);
        if (sumFp != NULL) fclose(sumFp);
        return;
    }

    fprintf(resFp, "SZABIST ELECTION RESULTS (%s)\n\n", ts);
    printf("\n=== RESULTS & SUMMARY ===\n");

    for (p = 0; p < posCount; p++) {
        fprintf(resFp, "Position: %s (Valid: %d, Skips: %d)\n",
                positions[p], posValidVotes[p], posSkips[p]);
        printf("\nPosition: %s (Valid: %d, Skips: %d)\n",
               positions[p], posValidVotes[p], posSkips[p]);

        if (posValidVotes[p] == 0) {
            fprintf(resFp, "  Status: VACANT\n\n");
            printf("  Status: VACANT\n");
            continue;
        }

        for (i = 0; i < candCount; i++) {
            if (equalsIgnoreCase(candPos[i], positions[p])) {
                if (posTied[p] && candIsTied[i]) {
                    fprintf(resFp, "  - [%s] %s (%s): %d votes (Run-off: %d)\n",
                            candID[i], candName[i], candDept[i], candVotes[i], candRunoffVotes[i]);
                    printf("  - [%s] %s (%s): %d votes (Run-off: %d)\n",
                           candID[i], candName[i], candDept[i], candVotes[i], candRunoffVotes[i]);
                } else {
                    fprintf(resFp, "  - [%s] %s (%s): %d votes\n",
                            candID[i], candName[i], candDept[i], candVotes[i]);
                    printf("  - [%s] %s (%s): %d votes\n",
                           candID[i], candName[i], candDept[i], candVotes[i]);
                }
            }
        }

        if (!posTied[p]) {
            int maxV = -1, winIdx = -1;
            for (i = 0; i < candCount; i++) {
                if (equalsIgnoreCase(candPos[i], positions[p]) && candVotes[i] > maxV) {
                    maxV = candVotes[i];
                    winIdx = i;
                }
            }
            if (winIdx != -1) {
                fprintf(resFp, "  WINNER: [%s] %s (%d votes)\n\n", candID[winIdx], candName[winIdx], maxV);
                printf("  WINNER: [%s] %s (%d votes)\n", candID[winIdx], candName[winIdx], maxV);
            }
        } else {
            int maxR = 0, topR = 0, winR = -1;
            for (i = 0; i < candCount; i++) {
                if (equalsIgnoreCase(candPos[i], positions[p]) && candIsTied[i] && candRunoffVotes[i] > maxR) {
                    maxR = candRunoffVotes[i];
                }
            }
            if (maxR > 0) {
                for (i = 0; i < candCount; i++) {
                    if (equalsIgnoreCase(candPos[i], positions[p]) && candIsTied[i] && candRunoffVotes[i] == maxR) {
                        topR++;
                        winR = i;
                    }
                }
            }
            if (maxR > 0 && topR == 1 && winR != -1) {
                runoffResolved[p] = 1;
                fprintf(resFp, "  RUN-OFF WINNER: [%s] %s (%d run-off votes)\n\n",
                        candID[winR], candName[winR], maxR);
                printf("  RUN-OFF WINNER: [%s] %s (%d run-off votes)\n",
                       candID[winR], candName[winR], maxR);
            } else {
                fprintf(resFp, "  TIE AT THE TOP! Use Option 9 for Run-Off Voting.\n\n");
                printf("  TIE AT THE TOP! Use Option 9 for Run-Off Voting.\n");
            }
        }
    }

    fprintf(sumFp, "SZABIST ELECTION SUMMARY (%s)\n", ts);
    fprintf(sumFp, "Registered Voters : %d\n", voterCount);
    fprintf(sumFp, "Voters Who Voted  : %d\n", voted);
    fprintf(sumFp, "Turnout           : %.2f%%\n", turnout);
    fprintf(sumFp, "Total Valid Votes : %d\n", valid);
    fprintf(sumFp, "Total Skips       : %d\n\n", skips);
    for (p = 0; p < posCount; p++) {
        const char *status = "DECIDED";
        if (posValidVotes[p] == 0) {
            status = "VACANT";
        } else if (posTied[p]) {
            status = runoffResolved[p] ? "DECIDED (RUN-OFF)" : "TIED";
        }
        fprintf(sumFp, "- %-20s | Valid: %d | Skips: %d | %s\n",
                positions[p], posValidVotes[p], posSkips[p], status);
    }

    fclose(resFp);
    fclose(sumFp);
    replaceWithTemp("temp_results.txt", FILE_RESULTS);
    replaceWithTemp("temp_summary.txt", FILE_SUMMARY);

    printf("\nTurnout: %d/%d (%.2f%%) | Valid Votes: %d | Skips: %d\n",
           voted, voterCount, turnout, valid, skips);
    printf("Saved to %s and %s.\n", FILE_RESULTS, FILE_SUMMARY);
}

void appendTurnoutHistory(void) {
    int voted = 0, valid = 0, skips = 0;
    double turnout = 0.0;
    char dateBuf[MAX_STR];
    FILE *fp;

    tallyVotes(&voted, &valid, &skips);
    if (voterCount > 0) {
        turnout = ((double)voted / (double)voterCount) * 100.0;
    }
    getTimestamp(dateBuf, sizeof(dateBuf), 1);

    fp = fopen(FILE_TURNOUT_HISTORY, "a");
    if (fp != NULL) {
        fprintf(fp, "%s,Registered:%d,Voted:%d,Turnout:%.2f%%\n",
                dateBuf, voterCount, voted, turnout);
        fclose(fp);
        printf("Turnout history saved to %s.\n", FILE_TURNOUT_HISTORY);
    }
}

void viewTurnoutHistory(void) {
    FILE *fp = fopen(FILE_TURNOUT_HISTORY, "r");
    char line[MAX_LINE];
    printf("\n--- Turnout History (%s) ---\n", FILE_TURNOUT_HISTORY);
    if (fp == NULL) {
        printf("No turnout history yet (saved automatically when voting closes).\n");
        return;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        printf("  %s", line);
    }
    fclose(fp);
}
