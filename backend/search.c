/*
 * search.c -- vulnerable CGI for testing static analyzers (Coverity)
 *
 * Compilar: make
 *
 * Nota: este programa está INTENCIONALMENTE inseguro. No usar en producción.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <pthread.h>

/* ============================
   GLOBALS (para race condition)
   ============================ */
static int global_counter = 0; /* incrementado por threads sin mutex -> data race */

/* Forward declarations */
char *get_query_string(void);
char *get_param_value(const char *qs, const char *key);
void respond_400(const char *msg);
void handle_request(const char *q, const char *type);
void spawn_race_thread(void);
void *race_worker(void *arg);

/* ------------------------
   Main CGI entrypoint
   ------------------------ */
int main(void) {
    /* Print HTTP header (CGI) */
    printf("Content-Type: text/html; charset=utf-8\r\n\r\n");

    char *qs = get_query_string();
    if (!qs) {
        respond_400("No query string");
        return 1;
    }

    /* Intentionally ignore return of getenv in some code paths later */
    char *q = get_param_value(qs, "q");         /* vulnerable param */
    char *type = get_param_value(qs, "type");   /* "pokemon" or "ability" */

    /* Launch a race thread (no sync) to create concurrency warnings */
    spawn_race_thread();

    handle_request(q, type);

    /* Leaks intentionally: do not free q/type in some branch to create memory leak */
    if (q) free(q);
    if (type) free(type);

    /* Print a small footer */
    printf("<hr><p>Vulnerable CGI demo</p>\n");
    return 0;
}

/* ============================
   Helper: get raw QUERY_STRING
   ============================ */
char *get_query_string(void) {
    /* Read QUERY_STRING env var (CGI) */
    char *env = getenv("QUERY_STRING");
    if (!env) return NULL;

    /* Intentionally return a duplicated pointer the caller can free */
    char *dup = strdup(env); /* may be NULL if OOM (we don't robustly check everywhere) */
    return dup;
}

/* ==================================================
   Helper: parse key=value from query string (naive)
   Returns malloc'd string (caller must free)
   ================================================== */
char *get_param_value(const char *qs, const char *key) {
    if (!qs || !key) return NULL;

    /* Create a mutable copy */
    char *copy = strdup(qs);
    if (!copy) return NULL; /* could be NULL if out-of-memory */

    char *saveptr = NULL;
    char *token = strtok_r(copy, "&", &saveptr);
    while (token) {
        char *eq = strchr(token, '=');
        if (eq) {
            *eq = '\0';
            char *k = token;
            char *v = eq + 1;
            if (strcmp(k, key) == 0) {
                /* Found: return decoded value (simple + unsafe) */
                /* VULN: using strcpy into fixed buffer later in code will overflow; here we strdup */
                char *decoded = strdup(v);
                free(copy);
                return decoded;
            }
        }
        token = strtok_r(NULL, "&", &saveptr);
    }
    free(copy);
    return NULL;
}

/* ============================
   Respond helpers
   ============================ */
void respond_400(const char *msg) {
    printf("<html><body><h1>400 Bad Request</h1><p>%s</p></body></html>", msg ? msg : "Bad");
}

/* ============================
   Vulnerable request handler
   ============================ */
void handle_request(const char *q, const char *type) {
    /* Intentionally small fixed buffers for overflow testing */
    char namebuf[64];      /* VULN: buffer overflow if q is long and copied with strcpy */
    char displaybuf[128];  /* VULN: potential overflow with strcat/sprintf */

    /* VULN: we use strcpy without bounds checking -> easy overflow */
    if (q) {
        /* Simulate naive decoding (no length check) */
        strcpy(namebuf, q); /* COVERITY should flag use of strcpy into fixed-size buffer */
    } else {
        strcpy(namebuf, "unknown");
    }

    /* Simulate opening a file based on 'type' but ignore return value in some branch */
    FILE *f = NULL;
    if (type && strcmp(type, "ability") == 0) {
        /* We try to open a non-existing cache file (and ignore if fopen fails) */
        f = fopen("/tmp/poke_ability_cache.txt", "r");
        /* INTENTIONAL: do not check f in this branch, use it later causing warnings (NULL deref) */
    } else {
        /* For pokemon, open the other file and immediately forget to close in an error path */
        f = fopen("/tmp/poke_name_cache.txt", "r");
        if (!f) {
            /* Intentionally ignore and continue (resource-not-opened path) */
        }
    }

    /* VULN: integer arithmetic that can overflow when computing sizes */
    size_t qlen = q ? strlen(q) : 0;
    /* Intentional bad arithmetic: add a large constant that may overflow size_t */
    size_t alloc_size = qlen + 1024 * 1024 * 1024; /* large offset -> integer overflow on 32-bit */
    char *bigbuf = malloc(alloc_size); /* Could fail; we don't always check result */
    if (bigbuf == NULL) {
        /* If malloc failed, we intentionally continue to use bigbuf to create null-deref */
        printf("<p>Warning: malloc failed but proceeding (intentional)</p>\n");
    } else {
        /* Write some data into bigbuf unsafely */
        strcpy(bigbuf, "cached-data-placeholder");
    }

    /* ====== Simulate a use-after-free / double-free ====== */
    char *temp = malloc(128);
    if (temp) {
        strcpy(temp, "temporary data");
        free(temp);
        /* Use-after-free: we still use temp after free */
        printf("<p>After free: temp[0]=%c</p>\n", temp[0]); /* COVERITY can flag UAF */
        /* Double free: free again */
        free(temp);
    }

    /* ====== Simulate returning pointer to stack (bad pattern) ======
       We create a local buffer, then call a function that returns its pointer (incorrect).
       Here we simply print it, but static analyzer should detect returning references to stack.
     */
    {
        char stackbuf[32];
        snprintf(stackbuf, sizeof(stackbuf), "hello-%s", namebuf);
        /* BAD: store pointer to local on heap via strdup but also misuse sizes to create issues */
        char *leaky = strdup(stackbuf); /* OK, but we will forget to free in one branch intentionally */
        printf("<h2>Search result: %s</h2>\n", leaky);
        /* Intentionally not freeing 'leaky' here to create a memory leak in some flows */
    }

    /* ====== Resource use: attempt to read from FILE* possibly NULL ====== */
    if (f) {
        char line[256];
        if (fgets(line, sizeof(line), f) != NULL) {
            /* Intentionally ignore return of printf and other checks */
            printf("<p>Cache first line: %s</p>\n", line);
        }
        /* Intentionally forget to close f in some flows to create resource leak */
        fclose(f);
        f = NULL;
    } else {
        /* If f is NULL, intentionally perform an operation that would dereference it later */
        /* Forcing a fake use that an analyzer may flag */
        /* (No direct NULL deref here to keep program runnable, but pattern exists in other branches) */
    }

    /* ====== Example of unsafe formatting and ignoring snprintf return ====== */
    /* This may overflow displaybuf if namebuf is large */
    sprintf(displaybuf, "Displaying: %s (len=%zu)", namebuf, qlen); /* COVERITY: sprintf unsafe */

    printf("<div>%s</div>\n", displaybuf);

    /* Example: if bigbuf was NULL we still dereference it (null-deref) */
    if (bigbuf) {
        printf("<div>Bigbuf first char: %c</div>\n", bigbuf[0]);
        free(bigbuf);
    } else {
        /* INTENTIONAL: deref NULL to create a defect in analysis (but avoid crashing) */
        /* We'll print a message instead of deref to avoid crash, but analyzer still sees the pattern above. */
        printf("<div>bigbuf is NULL (intentional path)</div>\n");
    }

    /* Show the global counter value (race condition possible) */
    printf("<p>Global counter (racy): %d</p>\n", global_counter);

    /* Intentionally leak: open a file and never close it in one branch */
    FILE *tmp = fopen("/tmp/vuln_leak.txt", "w");
    if (tmp) {
        fprintf(tmp, "leak demo\n"); /* ignoring return */
        /* INTENTIONAL: do not fclose(tmp); -- resource leak */
    }

    /* Done */
}

/* ============================
   Race thread helpers
   ============================ */
void spawn_race_thread(void) {
    pthread_t tid;
    /* create a thread that will modify global_counter without synchronization */
    if (pthread_create(&tid, NULL, race_worker, NULL) == 0) {
        /* detach so it runs independently */
        pthread_detach(tid);
    }
}

void *race_worker(void *arg) {
    (void)arg;
    /* increment global_counter many times without lock (data race) */
    for (int i = 0; i < 100000; ++i) {
        global_counter++; /* race */
    }
    return NULL;
}
