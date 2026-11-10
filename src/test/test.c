#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <terminal_colors/terminal_colors.h>
#include <test/test.h>

#ifndef NTEST

typedef struct {
        char *name;
        char *file;
        size_t line;
        test_body_t body;
} test_t;

typedef struct {
        size_t num_tests;
        size_t num_allocated_tests;
        test_t *tests;
} test_list_t;

typedef struct {
        bool run_all_tests;
        bool run_program;
        bool list_tests;
        bool print_help;
        size_t num_tests_to_run;
        const char **tests_to_run;
} test_configs_t;

constexpr int EXIT_ASSERT_FAILED        = 1;
constexpr int EXIT_PIPE_CREATION_FAILED = -1;
constexpr int EXIT_PIPE_WRITE_FAILED    = -2;
constexpr size_t BUFFER_SIZE            = 2048;

constexpr char RUN_TEST[]      = "--run-test";
constexpr char LIST_TESTS[]    = "--list-tests";
constexpr char RUN_ALL_TESTS[] = "--run-all-tests";
constexpr char HELP_TEST[]     = "--help-test";

static int test_pipe[2];

static test_list_t registered_tests = {0, 0, NULL};

static void expand_test_list(test_list_t *test_list);

void register_test(const char *name, const char *file, size_t line,
                   test_body_t test_body) {
        expand_test_list(&registered_tests);
        registered_tests.tests[registered_tests.num_tests++] =
            (test_t){.name = strdup(name),
                     .file = strdup(file),
                     .line = line,
                     .body = test_body};
}

void assert_that_implementation(bool condition, const char *file, int line) {
	if (condition)
		return;
        char buffer[BUFFER_SIZE];
        snprintf(buffer, BUFFER_SIZE, "Assertion at %s:%d failed", file, line);
        if (write(test_pipe[1], buffer, BUFFER_SIZE) < 0) {
                fprintf(stderr, "%sCould not send message through pipe%s\n",
                        RED, RESET);
                exit(EXIT_PIPE_WRITE_FAILED);
        }
        close(test_pipe[1]);
        exit(EXIT_ASSERT_FAILED);
}

static void initialize_test(void) {
        if (pipe(test_pipe)) {
                fprintf(stderr, "%sCouldn't create_test pipes%s\n", RED,
                        RESET);
                exit(EXIT_PIPE_CREATION_FAILED);
        }
}

static void test_passed(void) {
        exit(EXIT_SUCCESS);
}

static bool timedout_read(int file_descriptor, char *buffer,
                          size_t buffer_size) {
        fd_set read_file_descriptor;
        FD_ZERO(&read_file_descriptor);
        FD_SET(file_descriptor, &read_file_descriptor);
        struct timeval timeout = {.tv_sec = 0, .tv_usec = 10000};
        int status = select(file_descriptor + 1, &read_file_descriptor, NULL,
                            NULL, &timeout);
        if (status <= 0) {
                return false;
        } else if (read(file_descriptor, buffer, buffer_size) < 0) {
                return false;
        } else {
                return true;
        }
}

static void finalize_test(pid_t test_id, const char *name) {
        int test_process_status = 0;
        waitpid(test_id, &test_process_status, 0);
        if (WIFEXITED(test_process_status)) {
                int exit_status = WEXITSTATUS(test_process_status);
                if (exit_status == EXIT_SUCCESS) {
                        printf("%sTest %s passed%s\n", GREEN, name, RESET);
                } else if (exit_status == EXIT_ASSERT_FAILED) {
                        char buffer[BUFFER_SIZE];
                        if (timedout_read(test_pipe[0], buffer, BUFFER_SIZE)) {
                                printf("%sTest %s failed: %s%s\n", RED, name,
                                       buffer, RESET);
                        } else {
                                fprintf(stderr, "%sCould not read pipe%s", RED,
                                        RESET);
                        }
                }
        } else if (WCOREDUMP(test_process_status)) {
                printf("%sTest %s failed: Core dumped (pid: %d)%s\n", RED,
                       name, test_id, RESET);
        } else {
                printf("%sNot yet implemented status %d%s\n", BLUE,
                       test_process_status, RESET);
        }
        close(test_pipe[0]);
}

static void expand_test_list(test_list_t *test_list) {
        if (test_list->num_tests == test_list->num_allocated_tests) {
                test_list->num_allocated_tests +=
                    test_list->num_allocated_tests + 1;
                test_list->tests = (test_t *)realloc(
                    test_list->tests,
                    test_list->num_allocated_tests * sizeof(test_t));
        }
}

static test_configs_t parse_arguments(int num_arguments,
                                      const char **argument_list) {
        size_t num_tests_to_run = 0;
        for (const char **argument = argument_list;
             (size_t)(argument - argument_list) < num_arguments &&
             *argument != NULL;
             argument++) {
                if (strcmp(*argument, RUN_TEST) == 0) {
                        num_tests_to_run++;
                        argument++;
                }
        }
        bool run_all_tests = false;
        bool run_program   = true;
        bool list_tests    = false;
        bool print_help    = false;
        const char **tests_to_run =
            num_tests_to_run > 0 ?
                (const char **)malloc(num_tests_to_run * sizeof(char *)) :
                NULL;
        const char **write_to  = argument_list;
        const char **next_test = tests_to_run;
        for (const char **argument = argument_list;
             (size_t)(argument - argument_list) < num_arguments &&
             *argument != NULL;
             argument++) {
                if (strcmp(*argument, RUN_TEST) == 0) {
                        argument++;
                        *(next_test++) = *argument;
                } else if (strcmp(*argument, LIST_TESTS) == 0) {
                        list_tests  = true;
                        run_program = false;
                } else if (strcmp(*argument, RUN_ALL_TESTS) == 0) {
                        run_all_tests = true;
                        run_program   = false;
                } else if (strcmp(*argument, HELP_TEST) == 0) {
                        print_help = true;
                } else {
                        *(write_to++) = *argument;
                }
        }
        if (num_tests_to_run > 0 && !run_all_tests) {
                run_program = false;
        } else if (num_tests_to_run == 0) {
                run_all_tests = true;
        }
        *write_to = NULL;
        return (test_configs_t){.run_all_tests    = run_all_tests,
                                .run_program      = run_program,
                                .list_tests       = list_tests,
                                .print_help       = print_help,
                                .num_tests_to_run = num_tests_to_run,
                                .tests_to_run     = tests_to_run};
}

static void print_all_tests() {
        printf("%sAvailable tests:%s\n", BLUE, RESET);
        for (size_t test_index = 0; test_index < registered_tests.num_tests;
             test_index++) {
                test_t test = registered_tests.tests[test_index];
                printf("%s%s:%lu %s%s\n", BLUE, test.file, test.line,
                       test.name, RESET);
        }
}

static void print_test_help_message(int num_arguments,
                                    const char **argument_list) {
        printf("Usage: %s ... [%s <test_name>] [%s] [%s] [%s]\n",
               *argument_list, RUN_TEST, RUN_ALL_TESTS, LIST_TESTS, HELP_TEST);
}

static bool test_should_run(test_t test, test_configs_t configs) {
        if (configs.run_all_tests) {
                return true;
        } else {
                for (size_t index = 0; index < configs.num_tests_to_run;
                     index++) {
                        if (strcmp(test.name, configs.tests_to_run[index]) ==
                            0) {
                                return true;
                        }
                }
        }
        return false;
}

static void free_test_list(test_list_t list) {
	for (size_t index = 0; index < list.num_tests; index++) {
		free(list.tests[index].name);
		free(list.tests[index].file);
	}
	free(list.tests);
}

[[gnu::constructor(120)]]
void test_runner(int num_arguments, const char **argument_list) {
        if (registered_tests.num_tests == 0) {
                return;
        }
        test_configs_t config = parse_arguments(num_arguments, argument_list);
        if (config.list_tests || config.print_help) {
                if (config.list_tests) {
                        print_all_tests();
                }
                if (config.print_help) {
                        print_test_help_message(num_arguments, argument_list);
                }
        } else {
                for (size_t test_index = 0;
                     test_index < registered_tests.num_tests; test_index++) {
                        test_t test = registered_tests.tests[test_index];
                        if (!test_should_run(test, config)) {
                                continue;
                        }
                        printf("%sRunning test %s at %s:%lu%s\n", BLUE,
                               test.name, test.file, test.line, RESET);
                        initialize_test();
                        pid_t test_pid = fork();
                        if (test_pid == 0) {
                                test.body();
                                test_passed();
                        } else {
                                finalize_test(test_pid, test.name);
                        }
                }
        }
        free_test_list(registered_tests);
        free(config.tests_to_run);
        if (config.run_program) {
                return;
        } else {
                exit(EXIT_SUCCESS);
        }
}

#endif
