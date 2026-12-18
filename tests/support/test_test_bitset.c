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
#include <errno.h>
#include <string.h>
#include <signal.h>

#include "test_bitset.h"
#include "test_allocator.h"
#include "test_assert.h"

#define N_WORDS_DEFAULT 16
#define N_WORDS_MAX 1024
#define SKIP_NONE SIZE_MAX
#define CHILD_SETUP_FAILURE 125
#define STDERR_OUTPUT_SIZE 4096

/* UTILITIES */

typedef const void *Context;
typedef void (*ChildFn)(Context ctx);

typedef struct {
    uint64_t words[N_WORDS_MAX];
    size_t n_words;
    uint64_t *pwords;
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

typedef struct {
    uint64_t value;
    size_t word_idx;
    uint64_t word;
} TestCase;

static const TestCase testcases[] = {
    { .value =    0, .word_idx =  0, .word = UINT64_C(0x0000000000000001) },
    { .value =   31, .word_idx =  0, .word = UINT64_C(0x0000000080000000) },
    { .value =   32, .word_idx =  0, .word = UINT64_C(0x0000000100000000) },
    { .value =   63, .word_idx =  0, .word = UINT64_C(0x8000000000000000) },
    { .value =   64, .word_idx =  1, .word = UINT64_C(0x0000000000000001) },
    { .value =   65, .word_idx =  1, .word = UINT64_C(0x0000000000000002) },
    { .value = 1023, .word_idx = 15, .word = UINT64_C(0x8000000000000000) },
};

static const size_t n_cases = sizeof(testcases) / sizeof(testcases[0]);

typedef struct {
    int status;
    char stderr_output[STDERR_OUTPUT_SIZE];
    size_t stderr_len;
    bool truncated; // this is probably redundant
} ChildResult;

// This creates a subprocess via fork(), runs fn and returns
// the waitpid status.
static void run_in_child(
    ChildResult *result,
    ChildFn fn,
    Context ctx
);

static void check_aborts(
    ChildResult *result,
    ChildFn fn,
    Context ctx
);

static void check_exits_with(
    ChildResult *result,
    ChildFn fn,
    Context ctx,
    int code
);

static void destroy_and_check(Bitset *set);
static void check_zero_state(const Bitset *set);
static void check_initialized_state(const Bitset *set);
static void add_all_cases_and_check(Bitset *set);
static void report_pass(const char *name);
static uint64_t xorshift64(uint64_t *state);
static void fill_background(Bitset *set, uint64_t *seed);

/* UTILITIES END */

/* INIT */
// static void child_init_alloc_fail(void);
// static void child_init_null_ptr(void);
// static void child_init_non_zero_words(void);
// static void child_init_non_zero_n_words(void);
// static void child_init_non_zero(void);
// 
// static const uint64_t init_bad_args[] = {
//     0,
//     SIZE_MAX / sizeof(uint64_t) + 1
// };

// static uint64_t test_words[] = {
//     UINT64_C(0x0000000000000001),
//     UINT64_C(0x0000000000000002),
//     UINT64_C(0x0000000000000004),
//     UINT64_C(0x0000000000000008),
//     UINT64_C(0x0000000000000010),
//     UINT64_C(0x0000000000000020),
//     UINT64_C(0x0000000000000040),
//     UINT64_C(0x0000000000000080)
// };

static uint64_t dummy_word;

typedef struct {
    bool pass_null;
    Bitset start;
    size_t n_words;
    const char *cond;
} InitBadCase;

static const InitBadCase init_bad_cases[] = {
    {
        .pass_null = true,
        .start = { .words = NULL, .n_words = 0 },
        .n_words = 0,
        .cond = "set != NULL"
    },
    {
        .pass_null = false,
        .start = { .words = &dummy_word, .n_words = 0 },
        .n_words = 0,
        .cond = "set->words == NULL"
    }
};

static void child_init(Context ctx) {
    const InitBadCase *tc = ctx;

    Bitset set = tc->start;
    bitset_init(tc->pass_null ? NULL : &set, tc->n_words);
}

static void check_violation(
    ChildFn fn,
    InitBadCase *tc
)
{
    ChildResult result = {0};

    check_aborts(&result, fn, tc);

    CHECK(strstr(result.stderr_output, tc->cond) != NULL);
}
    
static void test_init_valid(void);
// static void test_init_alloc_failed(void);
static void test_init_failed_pre(void);
/* INIT END */

/* ADD */
static void test_add_sets_bits(void);
static void test_add_idempotent(void);
/* ADD END */

int main(void)
{
    test_init_valid();
    test_init_failed_pre();

    test_add_sets_bits();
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

static void test_init_failed_pre(void)
{
    size_t n_cases = sizeof(init_bad_cases) /
                     sizeof(init_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        InitBadCase tc = init_bad_cases[i];

        check_violation(child_init, &tc);
    }

    report_pass(__func__);
}

// static void child_init_alloc_fail(void)
// {
//     Bitset set = {0};
// 
//     force_alloc_fail(1);
//     bitset_init(&set, N_WORDS_DEFAULT);
// 
//     _exit(0);
// }
// 
// 
// static void test_init_alloc_failed(void)
// {
//     check_exits_with(
//         child_init_alloc_fail, EXIT_FAILURE
//     );
// }

// static void test_init_alloc_failed(void)
// {
//     // This is needed to prevent double printing
//     fflush(stdout);
//     fflush(stderr);
// 
//     // The idea is that we spawn a child process
//     // which will call bitset_init with failed calloc
//     // and we will be able to check of it exited properly.
//     // We wouldn't be able to do it in the main process,
//     // because the whole program including checks would be closed.
//     pid_t pid = fork();
// 
//     // pid < 0 means error,
//     // pid == 0 means we are inside a child process and
//     // pid > 0 means we are inside the parent process
// 
//     if (pid < 0) {
//         perror("fork");
//         exit(EXIT_FAILURE);
//     }
// 
//     if (pid == 0) {
//         // bitset_init has its own error message for the
//         // calloc fail and this line just redirects it to nowhere.
//         if (freopen("/dev/null", "w", stderr) == NULL) {
//             perror("freopen");
//             abort();
//         }
// 
//         Bitset set = {0};
// 
//         force_alloc_fail(1);
//         bitset_init(&set, N_WORDS_DEFAULT);
// 
//         // We use _exit() instead of exit() because exit() also
//         // performs some cleanups which should be done from
//         // the parent process and not from a child one.
//         _exit(0);
//     }
// 
//     int status;
// 
//     // The parent process will block here until
//     // the chuld with that pid ends.
//     // waitpid returns -1 on error. This check means
//     // that status is never read uninitialized in the next check.
//     CHECK(waitpid(pid, &status, 0) == pid);
// 
//     // This one checks if a process finished with exit(), _exit()
//     // or returning from main().
//     // If the process was aborted it will be false.
//     CHECK(WIFEXITED(status));
// 
//     CHECK(WEXITSTATUS(status) == EXIT_FAILURE);
// 
//     report_pass(__func__);
// }

/* INIT END */

/* ADD */

static void test_add_sets_bits(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    /* MULTIPLE VALUE ADDITION */

    bitset_clear(&set);
    add_all_cases_and_check(&set);

    /* MULTIPLE VALUE ADDITION (NON-EMPTY SET) */

    uint64_t seed = 31;

    fill_background(&set, &seed);

    add_all_cases_and_check(&set);

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_add_idempotent(void)
{
    Bitset set = {0};
    SetSnapshot snapshot = {0};

    uint64_t seed = 31;

    bitset_init(&set, N_WORDS_DEFAULT);

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];
    
        fill_background(&set, &seed);            /* non-zero words */
        bitset_add(&set, tc.value);              /* first call: puts the bit in */
    
        set_snapshot_save(&snapshot, &set);      /* state AFTER the first call */
    
        alloc_stats_reset();
        bitset_add(&set, tc.value);              /* second call: must be a no-op */
    
        check_no_alloc();
        set_snapshot_check_unchanged(&snapshot, &set, SKIP_NONE);
    }

    destroy_and_check(&set);

    report_pass(__func__);
}

/* ADD END */

static void run_in_child(
    ChildResult *result,
    ChildFn fn,
    Context ctx
)
{
    // This is needed to prevent double printing
    fflush(stdout);
    // fflush(stderr);

    // Proccess communication via pipe
    // The child writes to fds[1], the parent reads from fds[0]
    int fds[2];

    if (pipe(fds) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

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
        close(fds[0]);
        close(fds[1]);
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        // closing unused end of the pipe inside the child
        close(fds[0]);

        if (dup2(fds[1], STDERR_FILENO) == -1) {
            close(fds[1]);
            perror("dup2");
            _exit(CHILD_SETUP_FAILURE);
        }

        if (fds[1] != STDERR_FILENO) {
            close(fds[1]);
        }

        fn(ctx);

        // We use _exit() instead of exit() because exit() also
        // performs some cleanups which should be done from
        // the parent process and not from a child one.
        _exit(0);
    }

    // Inside the parent process
    close(fds[1]);
    
    // we need to drain the error output first
    size_t total = 0;
    size_t cap = STDERR_OUTPUT_SIZE - 1;

    char discard[256];

    // TODO: refactor this loop
    while (1) {
        fprintf(stdout, "total == %zu\n", total);
        ssize_t n;

        if (total < cap) {
            n = read(
                fds[0],
                result->stderr_output + total,
                cap - total
            );
            total += (size_t)n;
        } else {
            n = read(fds[0], discard, sizeof(discard));
            if (n > 0)
                result->truncated = true;
        }

        if (n < 0) {
            if (errno == EINTR)
                continue;

            perror("read");
            break;
        }

        if (n == 0)
            break;
    }

    result->stderr_output[total] = '\0';
    result->stderr_len = total;

    close(fds[0]);

    int status;

    // The parent process will block here until
    // the chuld with that pid ends.
    // waitpid returns -1 on error. This check means
    // that status is never read uninitialized in the next check.
    CHECK(waitpid(pid, &status, 0) == pid);

    if (WIFEXITED(status) && WEXITSTATUS(status) == CHILD_SETUP_FAILURE) {
        fprintf(stderr, "CHECK FAILED: %s:%d: child setup failed\n",
            __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }

    result->status = status;
}

static void check_aborts(
    ChildResult *result,
    ChildFn fn,
    Context ctx
)
{
    run_in_child(result, fn, ctx);

    CHECK(WIFSIGNALED(result->status));
    CHECK(WTERMSIG(result->status) == SIGABRT);
}

static void check_exits_with(
    ChildResult *result,
    ChildFn fn,
    Context ctx,
    int code
)
{
    run_in_child(result, fn, ctx);

    CHECK(WIFEXITED(result->status));
    CHECK(WEXITSTATUS(result->status) == code);
}

static void set_snapshot_save(
    SetSnapshot *snapshot,
    const Bitset *set
)
{
    CHECK(set->n_words <= N_WORDS_MAX);

    snapshot->n_words = set->n_words;
    snapshot->pwords = set->words;

    for (size_t i = 0; i < set->n_words; i++)
        snapshot->words[i] = set->words[i];
}

static void set_snapshot_check_unchanged(
    const SetSnapshot *snapshot,
    const Bitset *set,
    size_t skip_idx
)
{
    CHECK(set->words == snapshot->pwords);
    CHECK(set->n_words == snapshot->n_words);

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

static void add_all_cases_and_check(Bitset *set)
{
    SetSnapshot snapshot = {0};

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        set_snapshot_save(&snapshot, set);
        uint64_t old_word = set->words[tc.word_idx];

        alloc_stats_reset();
        bitset_add(set, tc.value);
        check_initialized_state(set);
        CHECK(set->words[tc.word_idx] == (old_word | tc.word));
        set_snapshot_check_unchanged(&snapshot, set, tc.word_idx);
        check_no_alloc();
    }
}

static void report_pass(const char *name)
{
    printf("[test_bitset]: %s passed.\n", name);
}

// State must be initialized to any non-zero 64-bit value
static uint64_t xorshift64(uint64_t *state) {
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return *state = x;
}

static void fill_background(Bitset *set, uint64_t *seed)
{
    for (size_t i = 0; i < set->n_words; i++)
        set->words[i] = xorshift64(seed);
}
