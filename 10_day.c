#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int id;
    int count;
} FreqEntry;

static int cmp_int_asc(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

static int cmp_freq_desc(const void *a, const void *b) {
    const FreqEntry *fa = (const FreqEntry *)a;
    const FreqEntry *fb = (const FreqEntry *)b;
    if (fa->count != fb->count) {
        return (fb->count > fa->count) - (fb->count < fa->count);
    }
    return (fb->id > fa->id) - (fb->id < fa->id);
}

static int cmp_freq_asc(const void *a, const void *b) {
    const FreqEntry *fa = (const FreqEntry *)a;
    const FreqEntry *fb = (const FreqEntry *)b;
    if (fa->count != fb->count) {
        return (fa->count > fb->count) - (fa->count < fa->count);
    }
    return (fa->id > fb->id) - (fa->id < fa->id);
}

static long long product_top_k(const FreqEntry *entries, int n_entries, int k,
                             int (*cmp)(const void *, const void *)) {
    FreqEntry *copy = malloc((size_t)n_entries * sizeof(*copy));
    if (!copy) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < n_entries; i++) {
        copy[i] = entries[i];
    }

    qsort(copy, (size_t)n_entries, sizeof(*copy), cmp);

    long long prod = 1;
    int limit = n_entries < k ? n_entries : k;
    for (int i = 0; i < limit; i++) {
        prod *= (long long)copy[i].id;
    }

    free(copy);
    return prod;
}

int main(int argc, char **argv) {
    FILE *fp = stdin;
    if (argc > 1) {
        fp = fopen(argv[1], "r");
        if (!fp) {
            perror("fopen");
            return EXIT_FAILURE;
        }
    }

    size_t cap = 256;
    size_t len = 0;
    int *ids = malloc(cap * sizeof(*ids));
    if (!ids) {
        perror("malloc");
        if (fp != stdin) fclose(fp);
        return EXIT_FAILURE;
    }

    int val;
    while (fscanf(fp, "%d", &val) == 1) {
        if (len == cap) {
            cap *= 2;
            int *tmp = realloc(ids, cap * sizeof(*ids));
            if (!tmp) {
                perror("realloc");
                free(ids);
                if (fp != stdin) fclose(fp);
                return EXIT_FAILURE;
            }
            ids = tmp;
        }
        ids[len++] = val;
    }

    if (fp != stdin) {
        fclose(fp);
    }

    if (len == 0) {
        fprintf(stderr, "No integer IDs found in input.\n");
        free(ids);
        return EXIT_FAILURE;
    }

    qsort(ids, len, sizeof(*ids), cmp_int_asc);

    FreqEntry *entries = malloc(len * sizeof(*entries));
    if (!entries) {
        perror("malloc");
        free(ids);
        return EXIT_FAILURE;
    }

    int n_entries = 0;
    size_t i = 0;
    while (i < len) {
        int cur_id = ids[i];
        int count = 0;
        while (i < len && ids[i] == cur_id) {
            count++;
            i++;
        }
        entries[n_entries].id = cur_id;
        entries[n_entries].count = count;
        n_entries++;
    }

    long long part1 = product_top_k(entries, n_entries, 3, cmp_freq_desc);
    long long part2 = product_top_k(entries, n_entries, 3, cmp_freq_asc);

    printf("Part 1: %lld\n", part1);
    printf("Part 2: %lld\n", part2);

    free(entries);
    free(ids);
    return 0;
}
