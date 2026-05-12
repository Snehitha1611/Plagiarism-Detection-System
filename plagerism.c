#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TEXT 5000
#define MAX_LEN 200
#define NUM_DOCS 5

/* ---------------- LINKED LIST ---------------- */

struct Node {
    char sentence[MAX_LEN];
    struct Node* next;
};

struct Node* create_node(char *text) {
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
    strcpy(newNode->sentence, text);
    newNode->next = NULL;
    return newNode;
}

void insert_node(struct Node **head, char *text) {
    struct Node* newNode = create_node(text);
    if (*head == NULL) { *head = newNode; return; }
    struct Node* temp = *head;
    while (temp->next != NULL) temp = temp->next;
    temp->next = newNode;
}

void free_list(struct Node* head) {
    struct Node* temp;
    while (head) { temp = head; head = head->next; free(temp); }
}

/* ---------------- FILE READ ---------------- */

void read_file(const char *filename, char *buffer) {
    FILE *fp = fopen(filename, "r");
    if (!fp) { printf("Error opening file: %s\n", filename); exit(1); }
    size_t len = fread(buffer, 1, MAX_TEXT - 1, fp);
    buffer[len] = '\0';
    fclose(fp);
}

/* ---------------- TRIM ---------------- */

void trim(char *str) {
    int i = 0, j = 0;
    while (str[i] == ' ') i++;
    while (str[i]) str[j++] = str[i++];
    str[j] = '\0';
}

/* ---------------- PREPROCESS ---------------- */

void preprocess(char *text) {
    int i, j = 0;
    char temp[MAX_TEXT];
    for (i = 0; text[i]; i++) {
        if (isalnum(text[i]) || text[i] == ' ' || text[i] == '.')
            temp[j++] = tolower(text[i]);
    }
    temp[j] = '\0';
    strcpy(text, temp);
}

/* ---------------- SPLIT INTO LINKED LIST ---------------- */

struct Node* split_to_list(char *text) {
    struct Node *head = NULL;
    char *token = strtok(text, ".");
    while (token != NULL) {
        trim(token);
        if (strlen(token) > 0)
            insert_node(&head, token);
        token = strtok(NULL, ".");
    }
    return head;
}

/* ---------------- KMP ---------------- */

void computeLPS(char *pat, int *lps) {
    int len = 0, i = 1;
    lps[0] = 0;
    while (pat[i]) {
        if (pat[i] == pat[len]) lps[i++] = ++len;
        else { if (len != 0) len = lps[len - 1]; else lps[i++] = 0; }
    }
}

int KMP(char *txt, char *pat) {
    int n = strlen(txt), m = strlen(pat);
    if (m == 0) return 0;
    int lps[m];
    computeLPS(pat, lps);
    int i = 0, j = 0;
    while (i < n) {
        if (txt[i] == pat[j]) { i++; j++; }
        if (j == m) return 1;
        else if (i < n && txt[i] != pat[j]) {
            if (j != 0) j = lps[j - 1]; else i++;
        }
    }
    return 0;
}

/* ---------------- LEVENSHTEIN ---------------- */

int min3(int a, int b, int c) {
    if (a < b && a < c) return a;
    if (b < c) return b;
    return c;
}

int levenshtein(char *s1, char *s2) {
    int m = strlen(s1), n = strlen(s2);
    int dp[m+1][n+1];
    for (int i = 0; i <= m; i++) {
        for (int j = 0; j <= n; j++) {
            if (i == 0) dp[i][j] = j;
            else if (j == 0) dp[i][j] = i;
            else if (s1[i-1] == s2[j-1]) dp[i][j] = dp[i-1][j-1];
            else dp[i][j] = 1 + min3(dp[i-1][j], dp[i][j-1], dp[i-1][j-1]);
        }
    }
    return dp[m][n];
}

/* ---------------- SIMILARITY ---------------- */

float similarity_score(char *s1, char *s2) {
    int dist = levenshtein(s1, s2);
    int max_len = strlen(s1) > strlen(s2) ? strlen(s1) : strlen(s2);
    if (max_len == 0) return 1.0;
    return 1.0 - ((float)dist / max_len);
}

/* ---------------- COMPARE FUNCTION ---------------- */

float compare_documents(struct Node *suspect_list, struct Node *ref_list,
                         const char *doc_name, int suspect_count) {

    int exact_matches = 0;
    int approx_matches = 0;
    float total_similarity = 0.0;

    printf("\n========================================\n");
    printf("  Comparing Suspect vs %s\n", doc_name);
    printf("========================================\n");

    struct Node *p1 = suspect_list;
    while (p1 != NULL) {
        int matched = 0;
        float best_sim = 0.0;
        char *best_sentence = NULL;

        struct Node *p2 = ref_list;
        while (p2 != NULL) {
            if (!matched && KMP(p2->sentence, p1->sentence)) {
                printf("\n[EXACT MATCH - 1.00]\n");
                printf("Suspect  : %s\n", p1->sentence);
                printf("%-8s : %s\n", doc_name, p2->sentence);
                exact_matches++;
                matched = 1;
                total_similarity += 1.0;
            } else if (!matched) {
                float sim = similarity_score(p1->sentence, p2->sentence);
                if (sim > best_sim) {
                    best_sim = sim;
                    best_sentence = p2->sentence;
                }
            }
            p2 = p2->next;
        }

        if (!matched && best_sim > 0.5) {
            printf("\n[APPROX MATCH - %.2f]\n", best_sim);
            printf("Suspect  : %s\n", p1->sentence);
            printf("%-8s : %s\n", doc_name, best_sentence);
            approx_matches++;
            total_similarity += best_sim;
        }

        p1 = p1->next;
    }

    float final_score = (suspect_count > 0)
        ? (total_similarity / suspect_count) * 100
        : 0;

    printf("\n--- Summary for %s ---\n", doc_name);
    printf("Exact Matches  : %d\n", exact_matches);
    printf("Approx Matches : %d\n", approx_matches);
    printf("Similarity     : %.2f%%\n", final_score);

    return final_score;
}

/* ---------------- MAIN ---------------- */

int main() {

    /* --- 5 reference document file paths --- */
    const char *doc_files[NUM_DOCS] = {
        "C:\\C project\\plagerism\\paper1.txt",
        "C:\\C project\\plagerism\\paper2.txt",
        "C:\\C project\\plagerism\\paper3.txt",
        "C:\\C project\\plagerism\\paper4.txt",
        "C:\\C project\\plagerism\\paper5.txt"
    };

    /* --- Display names --- */
    const char *doc_names[NUM_DOCS] = {
        "Paper1",
        "Paper2",
        "Paper3",
        "Paper4",
        "Paper5"
    };

    /* --- Read and preprocess suspect --- */
    char suspect_text[MAX_TEXT];
    read_file("C:\\C project\\plagerism\\suspect.txt", suspect_text);
    preprocess(suspect_text);

    char suspect_copy[MAX_TEXT];
    strcpy(suspect_copy, suspect_text);
    struct Node *suspect_list = split_to_list(suspect_copy);

    /* --- Count suspect sentences --- */
    int suspect_count = 0;
    struct Node *tmp = suspect_list;
    while (tmp) { suspect_count++; tmp = tmp->next; }

    printf("\n=====================================\n");
    printf("       PLAGIARISM DETECTION REPORT      \n");
    printf("  =====================================\n");
    printf("Suspect Document  : suspect.txt\n");
    printf("Total Sentences   : %d\n", suspect_count);
    printf("Comparing Against : %d Documents\n", NUM_DOCS);

    /* --- Store scores --- */
    float scores[NUM_DOCS];

    /* --- Compare suspect against each of 5 papers --- */
    for (int d = 0; d < NUM_DOCS; d++) {
        char ref_text[MAX_TEXT];
        read_file(doc_files[d], ref_text);
        preprocess(ref_text);

        char ref_copy[MAX_TEXT];
        strcpy(ref_copy, ref_text);
        struct Node *ref_list = split_to_list(ref_copy);

        scores[d] = compare_documents(suspect_list, ref_list,
                                       doc_names[d], suspect_count);
        free_list(ref_list);
    }

    /* --- Final Report --- */
    printf("\n=====================================\n");
    printf("         FINAL SIMILARITY REPORT      \n");
    printf(" =====================================\n");
    printf("%-10s  %s\n", "Document", "Similarity");
    printf("----------------------------------------\n");

    float highest_score = 0.0;
    int highest_index = 0;

    for (int d = 0; d < NUM_DOCS; d++) {
        printf("%-10s  %.2f%%\n", doc_names[d], scores[d]);
        if (scores[d] > highest_score) {
            highest_score = scores[d];
            highest_index = d;
        }
    }

    printf("----------------------------------------\n");

    /* --- Verdict --- */
    printf("\n>>> VERDICT <<<\n");
    if (highest_score >= 75.0) {
        printf("HIGH PLAGIARISM DETECTED!\n");
        printf("Suspect is most similar to : %s (%.2f%%)\n",
               doc_names[highest_index], highest_score);
    } else if (highest_score >= 50.0) {
        printf("MODERATE PLAGIARISM DETECTED.\n");
        printf("Suspect is most similar to : %s (%.2f%%)\n",
               doc_names[highest_index], highest_score);
    } else if (highest_score >= 25.0) {
        printf("LOW SIMILARITY DETECTED.\n");
        printf("Suspect is most similar to : %s (%.2f%%)\n",
               doc_names[highest_index], highest_score);
    } else {
        printf("NO SIGNIFICANT PLAGIARISM DETECTED.\n");
    }

    free_list(suspect_list);

    return 0;
}