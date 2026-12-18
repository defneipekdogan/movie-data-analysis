#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 128


static int is_space(int c) {
    return c==' ' || c=='\t' || c=='\n' || c=='\r' || c=='\v' || c=='\f';
}

static char *duplicate(const char *s) {
    size_t len = strlen(s) + 1;
    char *p = (char *)malloc(len);
    if (!p) return NULL;
    memcpy(p, s, len);
    return p;
}

static char *trim_ws(char *s) {
    char *end;
    while (*s && is_space((unsigned char)*s)) s++;
    if (*s == '\0') return s;
    end = s + strlen(s) - 1;
    while (end > s && is_space((unsigned char)*end)) end--;
    *(end + 1) = '\0';
    return s;
}


static void split_semicolon_12(char *line, char *out[12]) {
    int idx = 0;
    char *p = line;
    for (; idx < 11; idx++) {
        char *sep = strchr(p, ';');
        if (!sep) break;
        *sep = '\0';
        out[idx] = trim_ws(p);
        p = sep + 1;
    }
    out[idx++] = trim_ws(p);
    for (; idx < 12; idx++) out[idx] = (char *)"";
}


static char **tokenize_strv(const char *s, const char *delim) {
    if (!s || !*s) return NULL;

    char *copy = duplicate(s);
    if (!copy) return NULL;

    int cap = 8, n = 0;
    char **arr = (char **)malloc(cap * sizeof(char *));
    if (!arr) { free(copy); return NULL; }

    char *tok = strtok(copy, delim);
    while (tok) {
        if (n >= cap - 1) {
            cap *= 2;
            char **tmp = (char **)realloc(arr, cap * sizeof(char *));
            if (!tmp) {
                for (int i = 0; i < n; i++) free(arr[i]);
                free(arr); free(copy);
                return NULL;
            }
            arr = tmp;
        }
        arr[n++] = duplicate(trim_ws(tok));
        tok = strtok(NULL, delim);
    }
    arr[n] = NULL;
    free(copy);
    return arr;
}

static void print_strv(char **arr) {
    if (!arr) return;
    for (int i = 0; arr[i]; i++) {
        printf("%s", arr[i]);
        if (arr[i+1]) printf(", ");
    }
}

static void free_strv(char **arr) {
    if (!arr) return;
    for (int i = 0; arr[i]; i++) free(arr[i]);
    free(arr);
}



struct Budget {
    int budget;
    int year;
    char *title;
    char *titletype;
    char *top250;
};

struct Name {
    char *title;
    char **genre;
    char **directors;
    char *mustsee;
    double rating;
    double score;
    char *url;
};

static int cmp_budget(const void *a, const void *b) {
    const struct Budget *A = (const struct Budget *)a;
    const struct Budget *B = (const struct Budget *)b;
    if (B->year != A->year) return B->year - A->year;
    return B->budget - A->budget;
}
static int cmp_name(const void *a, const void *b) {
    const struct Name *A = (const struct Name *)a;
    const struct Name *B = (const struct Name *)b;
    return strcmp(A->title, B->title);
}
static int cmp_year_desc(const void *a, const void *b) {
    const struct Budget *A = (const struct Budget *)a;
    const struct Budget *B = (const struct Budget *)b;
    return B->year - A->year;
}
static int cmp_votes_desc(const void *a, const void *b) {
    const struct Name *A = (const struct Name *)a;
    const struct Name *B = (const struct Name *)b;
    if (B->score > A->score) return 1;
    if (B->score < A->score) return -1;
    return 0;
}

static int read_all(const char *path,
                    struct Budget **bud_out, int *bud_n,
                    struct Name **nam_out, int *nam_n) {
    FILE *fp = fopen(path, "r");
    if (!fp) { perror(path); return 0; }

    char line[4096];
    if (!fgets(line, sizeof(line), fp)) { fclose(fp); return 0; }

    int bcap = INITIAL_CAPACITY, n_b = 0;
    int ncap = INITIAL_CAPACITY, n_n = 0;
    struct Budget *B = (struct Budget *)malloc(bcap * sizeof(struct Budget));
    struct Name   *N = (struct Name   *)malloc(ncap * sizeof(struct Name));
    if (!B || !N) { fclose(fp); free(B); free(N); return 0; }

    int line_number = 1;
    while (fgets(line, sizeof(line), fp)) {
        ++line_number;
        int fields = 1;
        for (const char *c = line; *c; ++c)
            if (*c == ';') ++fields;
        if (fields != 12) {
            fprintf(stderr, "Skipping line %d: expected 12 fields, found %d.\n",
                    line_number, fields);
            continue;
        }
        char *t[12];
        split_semicolon_12(line, t);

        if (n_b >= bcap) { bcap *= 2; struct Budget *tmp = (struct Budget *)realloc(B, bcap * sizeof(struct Budget)); if (!tmp){fclose(fp); free(B); free(N); return 0;} B = tmp; }
        if (n_n >= ncap) { ncap *= 2; struct Name   *tmp = (struct Name   *)realloc(N, ncap * sizeof(struct Name  )); if (!tmp){fclose(fp); free(B); free(N); return 0;} N = tmp; }


        B[n_b].budget    = atoi(t[0]);
        B[n_b].title     = duplicate(t[1]);
        B[n_b].titletype = duplicate(t[2]);
        B[n_b].top250    = duplicate(t[9]);
        B[n_b].year      = atoi(t[6]);
        n_b++;


        N[n_n].title     = duplicate(t[1]);
        N[n_n].genre     = tokenize_strv(t[7], ",");
        N[n_n].directors = tokenize_strv(t[3], ",");
        N[n_n].mustsee   = (strcmp(t[10], "Y")==0) ? duplicate("Must See") : duplicate("");
        N[n_n].rating    = atof(t[4]);
        N[n_n].score     = atof(t[8]); /* votes */
        N[n_n].url       = duplicate(t[11]);
        n_n++;
    }
    fclose(fp);

    *bud_out = B; *bud_n = n_b;
    *nam_out = N; *nam_n = n_n;
    return 1;
}



static void listBudget(const struct Budget *B, int n_b) {
    if (!B || n_b <= 0) { printf("No data.\n"); return; }
    struct Budget *tmp = (struct Budget *)malloc(n_b * sizeof(struct Budget));
    if (!tmp) return;
    memcpy(tmp, B, n_b * sizeof(struct Budget));

    qsort(tmp, n_b, sizeof(struct Budget), cmp_budget);
    printf("Budget | Year | Title | Type | Top250\n");
    printf("------ | ---- | ----- | ---- | ------\n");
    for (int i = 0; i < n_b; i++) {
        printf("%d | %d | %s | %s | %s\n",
               tmp[i].budget, tmp[i].year,
               tmp[i].title ? tmp[i].title : "",
               tmp[i].titletype ? tmp[i].titletype : "",
               (tmp[i].top250 && strcmp(tmp[i].top250,"Y")==0) ? "Y" : "");
    }
    free(tmp);
}



static void listName(const struct Name *N, int n_n) {
    if (!N || n_n <= 0) { printf("No data.\n"); return; }
    struct Name *tmp = (struct Name *)malloc(n_n * sizeof(struct Name));
    if (!tmp) return;
    memcpy(tmp, N, n_n * sizeof(struct Name));
    qsort(tmp, n_n, sizeof(struct Name), cmp_name);

    printf("Title | Genres | Directors | MustSee | Rating | Votes | URL\n");
    printf("----- | ------ | --------- | ------- | ------ | ----- | ---\n");
    for (int i = 0; i < n_n; i++) {
        printf("%s | ", tmp[i].title ? tmp[i].title : "");
        print_strv(tmp[i].genre);
        printf(" | ");
        print_strv(tmp[i].directors);
        printf(" | %s | %.1f | %.0f | %s\n",
               (tmp[i].mustsee && tmp[i].mustsee[0]) ? tmp[i].mustsee : "",
               tmp[i].rating, tmp[i].score, tmp[i].url ? tmp[i].url : "");
    }
    free(tmp);
}

static int cmp_strptr(const void *a, const void *b) {
    const char *const *A = (const char *const *)a;
    const char *const *B = (const char *const *)b;
    return strcmp(*A, *B);
}
static void listGenreNames(const struct Name *N, int n_n) {
    int cap = INITIAL_CAPACITY, n = 0;
    char **G = (char **)malloc(cap * sizeof(char *));
    if (!G) { printf("Memory error.\n"); return; }

    for (int i = 0; i < n_n; i++) {
        if (!N[i].genre) continue;
        for (int j = 0; N[i].genre[j]; j++) {
            char *g = N[i].genre[j];
            int found = 0;
            for (int k = 0; k < n; k++) if (strcmp(G[k], g)==0) { found = 1; break; }
            if (!found) {
                if (n >= cap) { cap *= 2; char **tmp = (char **)realloc(G, cap * sizeof(char *)); if (!tmp){for(int t=0;t<n;t++)free(G[t]); free(G); printf("Memory error.\n"); return;} G = tmp; }
                G[n++] = duplicate(g);
            }
        }
    }
    qsort(G, n, sizeof(char *), cmp_strptr);
    printf("Genres:\n");
    for (int i = 0; i < n; i++) { printf("%s\n", G[i]); free(G[i]); }
    free(G);
}



static void listMoviesThroughYears(const struct Budget *B, int n_b) {
    if (!B || n_b <= 0) { printf("No data.\n"); return; }
    struct Budget *tmp = (struct Budget *)malloc(n_b * sizeof(struct Budget));
    if (!tmp) return;
    memcpy(tmp, B, n_b * sizeof(struct Budget));
    qsort(tmp, n_b, sizeof(struct Budget), cmp_year_desc);

    printf("Year | Title\n---- | -----\n");
    for (int i = 0; i < n_b; i++) printf("%d | %s\n", tmp[i].year, tmp[i].title ? tmp[i].title : "");
    free(tmp);
}



static void listMoviesByVotes(const struct Name *N, int n_n) {
    if (!N || n_n <= 0) { printf("No data.\n"); return; }
    struct Name *tmp = (struct Name *)malloc(n_n * sizeof(struct Name));
    if (!tmp) return;
    memcpy(tmp, N, n_n * sizeof(struct Name));
    qsort(tmp, n_n, sizeof(struct Name), cmp_votes_desc);

    printf("Title | Votes\n----- | -----\n");
    for (int i = 0; i < n_n; i++) printf("%s | %.0f\n", tmp[i].title ? tmp[i].title : "", tmp[i].score);
    free(tmp);
}


static void showMovieDetails(const struct Name *N, int n_n, const struct Budget *B, int n_b) {
    char q[256];
    printf("Enter movie title: "); getchar();
    if (!fgets(q, sizeof(q), stdin)) return;
    size_t L = strlen(q); if (L && q[L-1]=='\n') q[L-1]='\0';

    int idxN = -1;
    for (int i = 0; i < n_n; i++) {
        if (N[i].title && strcmp(N[i].title, q)==0) { idxN = i; break; }
    }
    if (idxN < 0) { printf("No movie found with title '%s'.\n", q); return; }

    int idxB = -1;
    for (int i = 0; i < n_b; i++) {
        if (B[i].title && strcmp(B[i].title, q)==0) { idxB = i; break; }
    }

    printf("\n=== Details for '%s' ===\n", N[idxN].title ? N[idxN].title : "");
    printf("Title     : %s\n", N[idxN].title ? N[idxN].title : "");
    if (idxB >= 0) {
        printf("Year      : %d\n", B[idxB].year);
        printf("Type      : %s\n", B[idxB].titletype ? B[idxB].titletype : "");
        printf("Budget    : %d\n", B[idxB].budget);
        printf("Top250    : %s\n", (B[idxB].top250 && strcmp(B[idxB].top250,"Y")==0) ? "Y" : "");
    } else {
        printf("Year      : \nType      : \nBudget    : \nTop250    : \n");
    }
    printf("Directors : "); print_strv(N[idxN].directors); printf("\n");
    printf("Genres    : "); print_strv(N[idxN].genre);     printf("\n");
    printf("Rating    : %.1f\n", N[idxN].rating);
    printf("Votes     : %.0f\n", N[idxN].score);
    printf("URL       : %s\n", N[idxN].url ? N[idxN].url : "");
}


static void listGenreFrequency(const struct Name *N, int n_n) {
    int cap = INITIAL_CAPACITY, n = 0;
    char **keys = (char **)malloc(cap * sizeof(char *));
    int  *vals = (int  *)malloc(cap * sizeof(int));
    if (!keys || !vals) { free(keys); free(vals); printf("Memory error.\n"); return; }

    for (int i = 0; i < n_n; i++) {
        if (!N[i].genre) continue;
        for (int j = 0; N[i].genre[j]; j++) {
            char *g = N[i].genre[j];
            int pos = -1;
            for (int k = 0; k < n; k++) if (strcmp(keys[k], g)==0) { pos = k; break; }
            if (pos >= 0) { vals[pos]++; }
            else {
                if (n >= cap) {
                    cap *= 2;
                    char **kt = (char **)realloc(keys, cap * sizeof(char *));
                    int  *vt  = (int  *)realloc(vals,  cap * sizeof(int));
                    if (kt) keys = kt;
                    if (vt) vals = vt;
                    if (!kt || !vt) {
                        for (int t = 0; t < n; t++) free(keys[t]);
                        free(keys); free(vals);
                        printf("Memory error.\n"); return;
                    }

                }
                keys[n] = duplicate(g);
                vals[n] = 1;
                n++;
            }
        }
    }

    for (int i = 0; i < n; i++) {
        int min = i;
        for (int j = i+1; j < n; j++)
            if (strcmp(keys[j], keys[min]) < 0) min = j;
        if (min != i) {
            char *ts = keys[i]; keys[i] = keys[min]; keys[min] = ts;
            int tv = vals[i];   vals[i] = vals[min]; vals[min] = tv;
        }
    }

    printf("Genre | Count\n----- | -----\n");
    for (int i = 0; i < n; i++) printf("%s | %d\n", keys[i], vals[i]);

    for (int i = 0; i < n; i++) free(keys[i]);
    free(keys); free(vals);
}


static void free_all(struct Budget *B, int n_b, struct Name *N, int n_n) {
    if (B) {
        for (int i = 0; i < n_b; i++) {
            free(B[i].title);
            free(B[i].titletype);
            free(B[i].top250);
        }
        free(B);
    }
    if (N) {
        for (int i = 0; i < n_n; i++) {
            free(N[i].title);
            free_strv(N[i].genre);
            free_strv(N[i].directors);
            free(N[i].mustsee);
            free(N[i].url);
        }
        free(N);
    }
}


int main() {
    struct Budget *B = NULL; int n_b = 0;
    struct Name   *N = NULL; int n_n = 0;

    if (!read_all("movie.txt", &B, &n_b, &N, &n_n)) {
        printf("Could not load movie.txt\n");
        return 1;
    }

    int choice;
    do {
        printf("\n=== Menu ===\n");
        printf("1. List Budget\n");
        printf("2. List Name\n");
        printf("3. List Genre Names\n");
        printf("4. List Movies Through the Years\n");
        printf("5. List Movies by Votes\n");
        printf("6. All Information of a Single Movie\n");
        printf("7. Genre Frequency\n");
        printf("8. Exit\n");
        printf("Choose an option: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Please enter 1-8.\n");
            while (getchar() != '\n');
            continue;
        }

        switch (choice) {
            case 1: listBudget(B, n_b); break;
            case 2: listName(N, n_n); break;
            case 3: listGenreNames(N, n_n); break;
            case 4: listMoviesThroughYears(B, n_b); break;
            case 5: listMoviesByVotes(N, n_n); break;
            case 6: showMovieDetails(N, n_n, B, n_b); break;
            case 7: listGenreFrequency(N, n_n); break;
            case 8: printf("Exiting...\n"); break;
            default: printf("Invalid option.\n"); break;
        }
    } while (choice != 8);

    free_all(B, n_b, N, n_n);
    return 0;
}
