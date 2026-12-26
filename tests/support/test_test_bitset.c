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
#include <sys/prctl.h>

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

static uint64_t dummy_word;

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
    Bitset start;
    uint64_t value;
    const char *cond;
    bool pass_null;
} ValueOpBadCase;

static const ValueOpBadCase value_op_bad_cases[] = {
    {
        .start = { .words = NULL, .n_words = 0 },
        .value = 0,
        .cond = "(set) != NULL",
        .pass_null = true
    },
    {
        .start = { .words = NULL, .n_words = 0 },
        .value = 1,
        .cond = "(set)->words != NULL",
        .pass_null = false
    },
    {
        .start = { .words = NULL, .n_words = 1 },
        .value = 1,
        .cond = "(set)->words != NULL",
        .pass_null = false
    },
    {
        .start = { .words = &dummy_word, .n_words = 0 },
        .value = 1,
        .cond = "(set)->n_words > 0",
        .pass_null = false
    },
    {
        .start = {
            .words = &dummy_word,
            .n_words = SIZE_MAX / sizeof(uint64_t) + 1
        },
        .value = 1,
        .cond = "(set)->n_words <= SIZE_MAX / sizeof(uint64_t)",
        .pass_null = false
    },
    {
        .start = { .words = &dummy_word, .n_words = 1 },
        .value = 64,
        .cond = "(value) / 64 < (set)->n_words",
        .pass_null = false
    }
};

typedef struct {
    int status;
    char stderr_output[STDERR_OUTPUT_SIZE];
    size_t stderr_len;
    bool truncated;
} ChildResult;

// This creates a subprocess via fork(), runs fn with the
// provided context and fill the result.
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

static void check_violation(
    ChildFn fn,
    Context ctx,
    const char *cond
);

static void destroy_and_check(Bitset *set);
static void check_zero_state(const Bitset *set);
static void check_initialized_state(const Bitset *set);
static void add_all_cases_and_check(Bitset *set);
static void add_all_cases_delete_and_check(Bitset *set);
static void report_pass(const char *name);
static uint64_t xorshift64(uint64_t *state);
static void fill_background(Bitset *set, uint64_t *seed);

/* UTILITIES END */



/* INIT */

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
        .n_words = 1,
        .cond = "set != NULL"
    },
    {
        .pass_null = false,
        .start = { .words = &dummy_word, .n_words = 0 },
        .n_words = 1,
        .cond = "set->words == NULL"
    },
    {
        .pass_null = false,
        .start = { .words = NULL, .n_words = 1 },
        .n_words = 1,
        .cond = "set->n_words == 0"
    },
    {
        .pass_null = false,
        .start = { .words = NULL, .n_words = 0 },
        .n_words = 0,
        .cond = "n_words > 0"
    },
    {
        .pass_null = false,
        .start = { .words = NULL, .n_words = 0 },
        .n_words = SIZE_MAX / sizeof(uint64_t) + 1,
        .cond = "n_words <= SIZE_MAX / sizeof(uint64_t)"
    }
};

static void child_init(Context ctx) {
    const InitBadCase *tc = ctx;

    Bitset set = tc->start;
    bitset_init(tc->pass_null ? NULL : &set, tc->n_words);
}

static void test_init_valid(void);
static void test_init_alloc_failed(void);
static void test_init_failed_pre(void);

/* INIT END */



/* DESTROY */

typedef struct {
    Bitset start;
    const char *cond;
} DestroyBadCase;

static const DestroyBadCase destroy_bad_cases[] = {
    {
        .start = { .words = &dummy_word, .n_words = 0 },
        .cond = "(set->words == NULL) == (set->n_words == 0)"
    },
    {
        .start = { .words = NULL, .n_words = 1 },
        .cond = "(set->words == NULL) == (set->n_words == 0)"
    }
};

static void child_destroy(Context ctx)
{
    const DestroyBadCase *tc = ctx;

    Bitset set = tc->start;
    bitset_destroy(&set);
}

static void test_destroy_null_set(void);
static void test_destroy_zero_state(void);
static void test_destroy_valid(void);
static void test_destroy_failed_pre(void);

/* DESTROY END */



/* ADD */

static void child_add(Context ctx)
{
    const ValueOpBadCase *tc = ctx;
    Bitset set = tc->start;

    bitset_add(tc->pass_null ? NULL : &set, tc->value);
}

static void test_add_sets_bits(void);
static void test_add_idempotent(void);
static void test_add_failed_pre(void);

/* ADD END */



/* DELETE */

static void child_delete(Context ctx)
{
    const ValueOpBadCase *tc = ctx;
    Bitset set = tc->start;

    bitset_delete(tc->pass_null ? NULL : &set, tc->value);
}

static void test_delete_removes_bits(void);
static void test_delete_idempotent(void);
static void test_delete_failed_pre(void);

/* DELETE END */



/* HAS */

static void child_has(Context ctx)
{
    const ValueOpBadCase *tc = ctx;

    bitset_has(tc->pass_null ? NULL : &tc->start, tc->value);
}

static void test_has_repeated_add_delete(void);
static void test_has_failed_pre(void);

/* HAS END */



/* TEST AND SET */

static void child_test_and_set(Context ctx)
{
    const ValueOpBadCase *tc = ctx;
    Bitset set = tc->start;

    bitset_test_and_set(tc->pass_null ? NULL : &set, tc->value);
}

static void test_test_and_set_value_is_set_initially(void);
static void test_test_and_set_value_is_not_set_initially(void);
static void test_test_and_set_failed_pre(void);

/* TEST AND SET END */



/* CLEAR */

typedef struct {
    Bitset start;
    const char *cond;
} ClearBadCase;

static const ClearBadCase clear_bad_cases[] = {
    {
        .start = { .words = &dummy_word, .n_words = 0 },
        .cond = "(set->words == NULL) == (set->n_words == 0)"
    },
    {
        .start = { .words = NULL, .n_words = 1 },
        .cond = "(set->words == NULL) == (set->n_words == 0)"
    },
    {
        .start = {
            .words = &dummy_word,
            .n_words = SIZE_MAX / sizeof(uint64_t) + 1
        },
        .cond = "set->n_words <= SIZE_MAX / sizeof(uint64_t)"
    }
};

static void child_clear(Context ctx)
{
    const ClearBadCase *tc = ctx;
    Bitset set = tc->start;

    bitset_clear(&set);
}

static void test_clear_null_set(void);
static void test_clear_zero_state(void);
static void test_clear_valid(void);
static void test_clear_idempotent(void);
static void test_clear_failed_pre(void);

/* CLEAR END */

int main(void)
{
    test_init_valid();
    test_init_alloc_failed();
    test_init_failed_pre();

    test_destroy_null_set();
    test_destroy_zero_state();
    test_destroy_valid();
    test_destroy_failed_pre();

    test_add_sets_bits();
    test_add_idempotent();
    test_add_failed_pre();

    test_delete_removes_bits();
    test_delete_idempotent();
    test_delete_failed_pre();

    test_has_repeated_add_delete();
    test_has_failed_pre();

    test_test_and_set_value_is_set_initially();
    test_test_and_set_value_is_not_set_initially();
    test_test_and_set_failed_pre();

    test_clear_null_set();
    test_clear_zero_state();
    test_clear_valid();
    test_clear_idempotent();
    test_clear_failed_pre();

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

static void child_init_alloc_fail(Context ctx)
{
    (void)ctx;
    Bitset set = {0};

    force_alloc_fail(1);
    bitset_init(&set, N_WORDS_DEFAULT);
}

static void test_init_alloc_failed(void)
{
    ChildResult result = {0};

    check_exits_with(
        &result,
        child_init_alloc_fail,
        NULL,
        EXIT_FAILURE
    );

    CHECK(
        strstr(
            result.stderr_output,
            "Failed to allocate memory"
        ) != NULL
    );

    report_pass(__func__);
}

static void test_init_failed_pre(void)
{
    size_t n_cases = sizeof(init_bad_cases) /
                     sizeof(init_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_init,
            &init_bad_cases[i],
            init_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* INIT END */



/* DESTROY */

static void test_destroy_null_set(void)
{
    alloc_stats_reset();
    bitset_destroy(NULL);
    check_no_alloc();

    report_pass(__func__);
}

static void test_destroy_zero_state(void)
{
    Bitset set = { .words = NULL, .n_words = 0 };

    alloc_stats_reset();
    bitset_destroy(&set);
    check_no_alloc();
    check_zero_state(&set);

    report_pass(__func__);
}

static void test_destroy_valid(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    alloc_stats_reset();
    bitset_destroy(&set);
    check_zero_state(&set);
    check_alloc(0, 0, 0, 1);

    report_pass(__func__);
}

static void test_destroy_failed_pre(void)
{
    size_t n_cases = sizeof(destroy_bad_cases) /
                     sizeof(destroy_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_destroy,
            &destroy_bad_cases[i],
            destroy_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* DESTROY END */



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

static void test_add_failed_pre(void)
{
    size_t n_cases = sizeof(value_op_bad_cases) /
                     sizeof(value_op_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_add,
            &value_op_bad_cases[i],
            value_op_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* ADD END */



/* DELETE */

static void test_delete_removes_bits(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    /* ADDING AND DELETING TO AN INITIALLY EMPTY SET */

    add_all_cases_delete_and_check(&set);

    /* ADDING AND DELETING TO A NON-EMPTY SET */

    uint64_t seed = 37;

    fill_background(&set, &seed);

    add_all_cases_delete_and_check(&set);

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_delete_idempotent(void)
{
    Bitset set = {0};
    SetSnapshot snapshot = {0};

    bitset_init(&set, N_WORDS_DEFAULT);
    check_initialized_state(&set);

    uint64_t seed = 61;
    fill_background(&set, &seed);

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        bitset_add(&set, tc.value);

        bitset_delete(&set, tc.value);

        set_snapshot_save(&snapshot, &set);

        CHECK((set.words[tc.word_idx] & tc.word) == 0);

        alloc_stats_reset();
        bitset_delete(&set, tc.value);

        check_initialized_state(&set);
        set_snapshot_check_unchanged(&snapshot, &set, SKIP_NONE);
        check_no_alloc();
    }

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_delete_failed_pre(void)
{
    size_t n_cases = sizeof(value_op_bad_cases) /
                     sizeof(value_op_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_delete,
            &value_op_bad_cases[i],
            value_op_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* DELETE END */



/* HAS */

static void add_and_check_has(Bitset *set)
{
    SetSnapshot snapshot = {0};

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        bitset_add(set, tc.value);
        set_snapshot_save(&snapshot, set);

        alloc_stats_reset();
        CHECK(bitset_has(set, tc.value) == true);

        check_initialized_state(set);
        set_snapshot_check_unchanged(&snapshot, set, SKIP_NONE);
        check_no_alloc();
    }
}

static void test_has_repeated_add_delete(void)
{
    Bitset set = {0};
    SetSnapshot snapshot = {0};

    bitset_init(&set, N_WORDS_DEFAULT);

    uint64_t seed = 61;
    fill_background(&set, &seed);

    add_and_check_has(&set);

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        bitset_delete(&set, tc.value);
        set_snapshot_save(&snapshot, &set);

        alloc_stats_reset();
        CHECK(bitset_has(&set, tc.value) == false);

        check_initialized_state(&set);
        set_snapshot_check_unchanged(&snapshot, &set, SKIP_NONE);
        check_no_alloc();
    }

    add_and_check_has(&set);

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_has_failed_pre(void)
{
    size_t n_cases = sizeof(value_op_bad_cases) /
                     sizeof(value_op_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_has,
            &value_op_bad_cases[i],
            value_op_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* HAS END */



/* TEST AND SET */

static void test_test_and_set_value_is_set_initially(void)
{
    Bitset set = {0};
    SetSnapshot snapshot = {0};

    bitset_init(&set, N_WORDS_DEFAULT);

    uint64_t seed = 31;
    fill_background(&set, &seed);

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        bitset_add(&set, tc.value);

        set_snapshot_save(&snapshot, &set);
        uint64_t old_word = set.words[tc.word_idx];

        alloc_stats_reset();
        CHECK(bitset_test_and_set(&set, tc.value) == true);
        check_initialized_state(&set);
        CHECK(set.words[tc.word_idx] == (old_word | tc.word));
        set_snapshot_check_unchanged(&snapshot, &set, SKIP_NONE);
        check_no_alloc();
    }

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_test_and_set_value_is_not_set_initially(void)
{
    Bitset set = {0};
    SetSnapshot snapshot = {0};

    bitset_init(&set, N_WORDS_DEFAULT);

    uint64_t seed = 31;
    fill_background(&set, &seed);

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        // in case of a randomly generated number equals to
        // one of test case numbers.
        bitset_delete(&set, tc.value);

        set_snapshot_save(&snapshot, &set);
        uint64_t old_word = set.words[tc.word_idx];

        alloc_stats_reset();
        CHECK(bitset_test_and_set(&set, tc.value) == false);
        check_initialized_state(&set);
        CHECK(set.words[tc.word_idx] == (old_word | tc.word));
        set_snapshot_check_unchanged(&snapshot, &set, tc.word_idx);
        check_no_alloc();
    }

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_test_and_set_failed_pre(void)
{
    size_t n_cases = sizeof(value_op_bad_cases) /
                     sizeof(value_op_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_test_and_set,
            &value_op_bad_cases[i],
            value_op_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* TEST AND SET END */



/* CLEAR */

static void test_clear_null_set(void)
{
    alloc_stats_reset();
    bitset_clear(NULL);

    check_no_alloc();

    report_pass(__func__);
}

static void test_clear_zero_state(void)
{
    Bitset set = {0};

    alloc_stats_reset();
    bitset_clear(&set);

    check_zero_state(&set);
    check_no_alloc();

    report_pass(__func__);
}

static void test_clear_valid(void)
{
    Bitset set = {0};

    bitset_init(&set, N_WORDS_DEFAULT);

    size_t old_n_words = set.n_words;
    uint64_t *old_words = set.words;

    uint64_t seed = 61;
    fill_background(&set, &seed);

    alloc_stats_reset();
    bitset_clear(&set);

    check_initialized_state(&set);
    CHECK(set.words == old_words);
    CHECK(set.n_words == old_n_words);
    check_no_alloc();

    for (size_t i = 0; i < set.n_words; i++)
        CHECK(set.words[i] == 0);

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_clear_idempotent(void)
{
    Bitset set = {0};
    SetSnapshot snapshot = {0};

    bitset_init(&set, N_WORDS_DEFAULT);

    uint64_t seed = 61;
    fill_background(&set, &seed);

    bitset_clear(&set);

    set_snapshot_save(&snapshot, &set);

    alloc_stats_reset();
    bitset_clear(&set);

    check_initialized_state(&set);
    set_snapshot_check_unchanged(&snapshot, &set, SKIP_NONE);
    check_no_alloc();

    destroy_and_check(&set);

    report_pass(__func__);
}

static void test_clear_failed_pre(void)
{
    size_t n_cases = sizeof(clear_bad_cases) /
                     sizeof(clear_bad_cases[0]);

    for (size_t i = 0; i < n_cases; i++) {
        check_violation(
            child_clear,
            &clear_bad_cases[i],
            clear_bad_cases[i].cond
        );
    }

    report_pass(__func__);
}

/* CLEAR END */



/* UTILITIES */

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
    // which will call the provided ChildFn
    // and we will be able to check if it exited properly.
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

        // The child is expected to crash (abort). Without this, every abort
        // starts the system's crash handler (core_pattern), which costs
        // ~100 ms+ per child. Linux-specific.
        (void)prctl(PR_SET_DUMPABLE, 0);

        fn(ctx);

        // We use _exit() instead of exit() because exit() also
        // performs some cleanups which should be done from
        // the parent process and not from a child one.
        _exit(0);
    }

    // Inside the parent process
    close(fds[1]);

    // we need to drain the error output first
    // so the child cannot block when the pipe is full
    size_t total = 0;
    size_t cap = STDERR_OUTPUT_SIZE - 1;

    char discard[256];
    bool truncated = false;

    while (1) {
        ssize_t n;

        n = read(
            fds[0],
            result->stderr_output + total,
            cap - total
        );

        if (n < 0) {
            if (errno == EINTR)
                continue;

            perror("read");
            break;
        }

        if (n == 0)
            break;

        total += (size_t)n;
        if (total == cap) {
            truncated = true;
            break;
        }
    }

    // draining the pipe
    if (truncated) {
        while (1) {
            ssize_t n;

            n = read(fds[0], discard, 256);

            if (n < 0) {
                if (errno == EINTR)
                    continue;

                perror("read");
                break;
            }

            if (n == 0)
                break;
        }

        result->truncated = true;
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

static void check_violation(
    ChildFn fn,
    Context ctx,
    const char *cond
)
{
    ChildResult result = {0};

    check_aborts(&result, fn, ctx);

    bool has_cond = strstr(result.stderr_output, cond) != NULL;

    bool has_title =
            strstr(result.stderr_output, "contract violation") != NULL;

    static const char *format_trunc =
        "[test_bitset]: check_violation stderr output: %s... (truncated)\n";

    static const char *format_full =
        "[test_bitset]: check_violation stderr output: %s\n";

    if (!has_cond || !has_title)
        fprintf(
            stderr,
            result.truncated ? format_trunc : format_full,
            result.stderr_output
        );

    CHECK(has_cond);
    CHECK(has_title);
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

static void add_all_cases_delete_and_check(Bitset *set)
{
    SetSnapshot snapshot = {0};

    for (size_t i = 0; i < n_cases; i++)
        bitset_add(set, testcases[i].value);

    for (size_t i = 0; i < n_cases; i++) {
        TestCase tc = testcases[i];

        set_snapshot_save(&snapshot, set);

        alloc_stats_reset();
        uint64_t old_word = set->words[tc.word_idx];
        bitset_delete(set, tc.value);

        check_initialized_state(set);
        CHECK(set->words[tc.word_idx] == (old_word & ~tc.word));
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
