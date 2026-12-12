// This is needed because C99 itself knows nothing
// about processes. With that set the compiler
// knows we are writing C99 along with POSIX.1-2008
// functions.
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdbool.h>

#include "test_bitset.h"
#include "test_allocator.h"
#include "test_assert.h"

#define N_WORDS_DEFAULT 16
#define N_WORDS_MAX 1024

typedef struct {
    uint64_t words[N_WORDS_MAX];
} SetSnapshot;

static void set_snapshot_save(
    SetSnapshot *snapshot,
    const Bitset *set
);

// This is used for checking whether a set and its
// snapshot are identical for all indices except
// skip_idx.
static void set_snapshot_check_unchanged(
    const SetSnapshot *snapshot,
    const Bitset *set,
    size_t skip_idx
);

static void destroy_and_check(Bitset *set);
static void check_zero_state(const Bitset *set);
static void check_initialized_state(const Bitset *set);
static void equal_except_nth(uint64_t a, uint64_t b, size_t n);
static void report_pass(const char *name);

/* INIT */
static void test_init_valid(void);
static void test_init_alloc_failed(void);
/* INIT END */

/* ADD */
static void test_add_valid(void);
static void test_add_zero(void);
static void test_add_max_value(void);
static void test_add_idempotent(void);
/* ADD END */

int main(void)
{
    test_init_valid();
    test_init_alloc_failed();

    test_add_valid();
    test_add_zero();
    test_add_max_value();
    test_add_idempotent();

    printf("[test_bitset]: all tests passed.\n");
    return 0;
}

/* INIT */
static void test_init_valid(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);

    check_initialized_state(&set);
    CHECK(set.n_words == N_WORDS_DEFAULT);

    for (size_t i = 0; i < N_WORDS_DEFAULT; i++)
        CHECK(set.words[i] == 0);

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_init_alloc_failed(void)
{
    // This is needed to prevent double printing
    fflush(stdout);
    fflush(stderr);

    // The idea is that we spawn a child process
    // which will call bitset_init with failed calloc
    // and we will be able to check of it exited properly.
    // We wouldn't be able to do it in the main process,
    // because the whole program including checks would be closed.
    pid_t pid = fork();

    // pid < 0 means error,
    // pid == 0 means we are inside a child process and
    // pid > 0 means we are inside the parent process

    if (pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        // bitset_init has its own error message for the
        // calloc fail and this line just redirects it to nowhere.
        if (freopen("/dev/null", "w", stderr) == NULL) {
            perror("freopen");
            abort();
        }

        Bitset set = {0};

        force_alloc_fail(1);
        bitset_init(&set, N_WORDS_DEFAULT);

        // We use _exit() instead of exit() because exit() also
        // performs some cleanups which should be done from
        // the parent process and not from a child one.
        _exit(0);
    }

    int status;

    // The parent process will block here until
    // the chuld with that pid ends.
    // waitpid returns -1 on error. This check means
    // that status is never read uninitialized in the next check.
    CHECK(waitpid(pid, &status, 0) == pid);

    // This one checks if a process finished with exit(), _exit()
    // or returning from main().
    // If the process was aborted it will be false.
    CHECK(WIFEXITED(status));

    CHECK(WEXITSTATUS(status) == EXIT_FAILURE);

    report_pass(__func__);
}

/* INIT END */

/* ADD */

static void test_add_valid(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    SetSnapshot snapshot = {0};

    set_snapshot_save(&snapshot, &set);

    uint64_t value = 31;
    size_t word_idx = value >> 6;
    size_t bit_idx = value & 63;

    uint64_t old_word = set.words[word_idx];
    CHECK(old_word == 0);

    alloc_stats_reset();
    bitset_add(&set, value);

    check_initialized_state(&set);
    CHECK(((set.words[word_idx] >> bit_idx) & 1) == 1);
    equal_except_nth(old_word, set.words[word_idx], bit_idx);
    set_snapshot_check_unchanged(&snapshot, &set, word_idx);
    check_no_alloc();

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_add_zero(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    SetSnapshot snapshot = {0};

    set_snapshot_save(&snapshot, &set);

    uint64_t old_word = set.words[0];
    CHECK(old_word == 0);

    alloc_stats_reset();
    bitset_add(&set, 0);

    check_initialized_state(&set);
    CHECK((set.words[0] & 1) == 1);
    equal_except_nth(old_word, set.words[0], 0);
    set_snapshot_check_unchanged(&snapshot, &set, 0);
    check_no_alloc();

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_add_max_value(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    SetSnapshot snapshot = {0};

    set_snapshot_save(&snapshot, &set);

    uint64_t value = N_WORDS_DEFAULT * 64 - 1;
    size_t word_idx = value >> 6;
    size_t bit_idx = value & 63;

    uint64_t old_word = set.words[word_idx];
    CHECK(old_word == 0);

    alloc_stats_reset();
    bitset_add(&set, value);

    check_initialized_state(&set);
    CHECK(((set.words[word_idx] >> bit_idx) & 1) == 1);
    equal_except_nth(old_word, set.words[word_idx], bit_idx);
    set_snapshot_check_unchanged(&snapshot, &set, word_idx);
    check_no_alloc();

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_add_idempotent(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    SetSnapshot snapshot = {0};

    set_snapshot_save(&snapshot, &set);

    uint64_t value = 31;
    size_t word_idx = value >> 6;
    size_t bit_idx = value & 63;

    uint64_t old_word = set.words[word_idx];
    CHECK(old_word == 0);

    alloc_stats_reset();
    bitset_add(&set, value);

    check_initialized_state(&set);
    CHECK(((set.words[word_idx] >> bit_idx) & 1) == 1);
    equal_except_nth(old_word, set.words[word_idx], bit_idx);
    set_snapshot_check_unchanged(&snapshot, &set, word_idx);
    check_no_alloc();

    set_snapshot_save(&snapshot, &set);
    old_word = set.words[word_idx];

    alloc_stats_reset();
    bitset_add(&set, value);

    check_initialized_state(&set);
    CHECK(((set.words[word_idx] >> bit_idx) & 1) == 1);

    for (size_t i = 0; i < set.n_words; i++)
        CHECK(snapshot.words[i] == set.words[i]);

    check_no_alloc();

    destroy_and_check(&set);

    report_pass(__func__);
}

/* ADD END */
static void set_snapshot_save(
    SetSnapshot *snapshot,
    const Bitset *set
)
{
    for (size_t i = 0; i < set->n_words; i++)
        snapshot->words[i] = set->words[i];
}

static void set_snapshot_check_unchanged(
    const SetSnapshot *snapshot,
    const Bitset *set,
    size_t skip_idx
)
{
    for (size_t i = 0; i < set->n_words; i++) {
        if (i != skip_idx)
            CHECK(snapshot->words[i] == set->words[i]);
    }
}

static void destroy_and_check(Bitset *set)
{
    alloc_stats_reset();
    bitset_destroy(set);
    check_zero_state(set);
    check_alloc(0, 0, 0, 1);
}

static void check_zero_state(const Bitset *set)
{
    CHECK(set->words == NULL);
    CHECK(set->n_words == 0);
}

static void check_initialized_state(const Bitset *set)
{
    CHECK(set->words != NULL);
    CHECK(set->n_words > 0);
}

static void equal_except_nth(uint64_t a, uint64_t b, size_t n)
{
    CHECK(((a ^ b) & ~(1ULL << n)) == 0);
}

static void report_pass(const char *name)
{
    printf("[test_bitset]: %s passed.\n", name);
}
