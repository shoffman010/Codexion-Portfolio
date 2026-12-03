NAME := codexion

BLUE := \033[34m
RED := \033[31m
RESET := \033[0m

CC := cc
CFLAGS := -Wall -Wextra -Werror -pthread
CPPFLAGS := -Iinclude -Idetails

SRC_DIR := src
SRC_NAMES := main.c \
	parsing.c \
	helper.c \
	simulation.c \
	simulation_sync.c \
	simulation_cleanup.c \
	simulation_state.c \
	monitor.c \
	time_sim.c \
	request_priority.c \
	request_heap.c \
	coder.c \
	coder_log.c \
	coder_compile.c \
	coder_rest.c \
	dongle_wait.c \
	dongle_wait_run.c \
	run_sim.c
SRC := $(addprefix $(SRC_DIR)/,$(SRC_NAMES))
HEADERS := include/codexion.h include/helper.h include/scheduler_internal.h

BUILD_DIR := .build
OBJ := $(SRC:%.c=$(BUILD_DIR)/%.o)
CORE_OBJ := $(filter-out $(BUILD_DIR)/$(SRC_DIR)/main.o,$(OBJ))

TEST_DIR := tests
TEST_NAMES := parsing lifecycle thread_ids scheduler dongles monitor compile \
	phases compile_clock completion retirement failures
TEST_TARGETS := $(addprefix test-,$(TEST_NAMES))
TEST_SRC := $(addprefix $(TEST_DIR)/test_,$(addsuffix .c,$(TEST_NAMES)))
TEST_OBJ := $(TEST_SRC:%.c=$(BUILD_DIR)/%.o)
TEST_COLOR_HEADER := $(TEST_DIR)/test_colors.h
DETAILS_OBJ := $(BUILD_DIR)/details/thread_details.o
FAILURE_OBJ := $(filter-out $(BUILD_DIR)/failure/main.o,\
	$(SRC:src/%.c=$(BUILD_DIR)/failure/%.o))

DEBUG_DIR := debug
DEBUG_BUILD_DIR := $(BUILD_DIR)/debug
DEBUG_BIN := $(DEBUG_BUILD_DIR)/codexion_debug
DEBUG_OBJ := $(SRC:%.c=$(DEBUG_BUILD_DIR)/%.o)
DEBUG_CFLAGS := $(CFLAGS) -g3 -O0 -fno-omit-frame-pointer
DEBUG_COMMANDS := $(DEBUG_DIR)/codexion.gdb

SANITIZER_ARGS ?= 5 60000 10 10 10 1 1 fifo
SANITIZER_CFLAGS := $(CFLAGS) -g3 -O1 -fno-omit-frame-pointer
ASAN_BUILD_DIR := $(BUILD_DIR)/asan
ASAN_BIN := $(ASAN_BUILD_DIR)/codexion_asan
ASAN_FLAGS := -fsanitize=address,undefined -fno-sanitize-recover=all
ASAN_OPTIONS ?= detect_leaks=1:halt_on_error=1:strict_string_checks=1
UBSAN_OPTIONS ?= halt_on_error=1:print_stacktrace=1
TSAN_BUILD_DIR := $(BUILD_DIR)/tsan
TSAN_BIN := $(TSAN_BUILD_DIR)/codexion_tsan
TSAN_FLAGS := -fsanitize=thread
TSAN_OPTIONS ?= halt_on_error=1:second_deadlock_stack=1

VALGRIND := valgrind
VALGRIND_ARGS ?= 5 60000 10 10 10 1 1 fifo
VALGRIND_COMMON := --error-exitcode=99 --num-callers=30
MEMCHECK_FLAGS := --tool=memcheck --leak-check=full \
	--show-leak-kinds=all --errors-for-leak-kinds=definite,indirect \
	--track-origins=yes --track-fds=yes
HELGRIND_FLAGS := --tool=helgrind --history-level=full \
	--fair-sched=yes
DRD_FLAGS := --tool=drd --check-stack-var=yes
SCHEDULER_TEST_BIN := $(BUILD_DIR)/tests/test_dongles

.NOTPARALLEL: valgrind sanitizers asan tsan

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

$(BUILD_DIR)/%.o: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

debug: $(DEBUG_BIN)

$(DEBUG_BIN): $(DEBUG_OBJ)
	@mkdir -p $(@D)
	$(CC) $(DEBUG_CFLAGS) $(DEBUG_OBJ) -o $@

$(DEBUG_BUILD_DIR)/%.o: %.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(DEBUG_CFLAGS) -c $< -o $@

debug-run: debug
	gdb --quiet -x $(DEBUG_COMMANDS) --args $(DEBUG_BIN) $(ARGS)

asan:
	@printf '%s\n' 'ASan + UBSan + leak detection: full test suite'
	ASAN_OPTIONS='$(ASAN_OPTIONS)' UBSAN_OPTIONS='$(UBSAN_OPTIONS)' \
		$(MAKE) NAME='$(ASAN_BIN)' BUILD_DIR='$(ASAN_BUILD_DIR)' \
		CFLAGS='$(SANITIZER_CFLAGS) $(ASAN_FLAGS)' all test
	@printf '%s\n' 'ASan + UBSan + leak detection: executable'
	ASAN_OPTIONS='$(ASAN_OPTIONS)' UBSAN_OPTIONS='$(UBSAN_OPTIONS)' \
		$(ASAN_BIN) $(SANITIZER_ARGS)

tsan:
	@printf '%s\n' 'TSan: full test suite'
	TSAN_OPTIONS='$(TSAN_OPTIONS)' \
		$(MAKE) NAME='$(TSAN_BIN)' BUILD_DIR='$(TSAN_BUILD_DIR)' \
		CFLAGS='$(SANITIZER_CFLAGS) $(TSAN_FLAGS)' all test
	@printf '%s\n' 'TSan: executable'
	TSAN_OPTIONS='$(TSAN_OPTIONS)' $(TSAN_BIN) $(SANITIZER_ARGS)

sanitizers: asan tsan

sanitizer-help:
	@printf '%b' '$(RED)'
	@printf '%s\n' \
		'Sanitizer targets:' \
		'  make asan             Run ASan, UBSan, leak checks, and all tests' \
		'  make tsan             Run TSan and all tests in a separate build' \
		'  make sanitizers       Run asan followed by tsan' \
		'' \
		'Simulation arguments:' \
		'  SANITIZER_ARGS="number_of_coders time_to_burnout time_to_compile' \
		'    time_to_debug time_to_refactor number_of_compiles_required' \
		'    dongle_cooldown scheduler"' \
		'  Default: $(SANITIZER_ARGS)' \
		'' \
		'Runtime option overrides:' \
		'  ASAN_OPTIONS="$(ASAN_OPTIONS)"' \
		'  UBSAN_OPTIONS="$(UBSAN_OPTIONS)"' \
		'  TSAN_OPTIONS="$(TSAN_OPTIONS)"' \
		'' \
		'Examples:' \
		'  make asan SANITIZER_ARGS="7 120000 20 20 20 2 5 edf"' \
		'  make asan ASAN_OPTIONS="detect_leaks=1:halt_on_error=1"' \
		'  make tsan TSAN_OPTIONS="halt_on_error=1:second_deadlock_stack=1"' \
		'' \
		'Artifacts: .build/asan and .build/tsan' \
		'Run sanitizers and Valgrind separately.'
	@printf '%b' '$(RESET)'

memcheck: debug $(SCHEDULER_TEST_BIN)
	@printf '%s\n' 'Memcheck: debug executable'
	$(VALGRIND) $(VALGRIND_COMMON) $(MEMCHECK_FLAGS) \
		$(DEBUG_BIN) $(VALGRIND_ARGS)
	@printf '%s\n' 'Memcheck: scheduler contention test'
	$(VALGRIND) $(VALGRIND_COMMON) $(MEMCHECK_FLAGS) \
		$(SCHEDULER_TEST_BIN)

helgrind: debug $(SCHEDULER_TEST_BIN)
	@printf '%s\n' 'Helgrind: debug executable'
	$(VALGRIND) $(VALGRIND_COMMON) $(HELGRIND_FLAGS) \
		$(DEBUG_BIN) $(VALGRIND_ARGS)
	@printf '%s\n' 'Helgrind: scheduler contention test'
	$(VALGRIND) $(VALGRIND_COMMON) $(HELGRIND_FLAGS) \
		$(SCHEDULER_TEST_BIN)

drd: debug $(SCHEDULER_TEST_BIN)
	@printf '%s\n' 'DRD: debug executable'
	$(VALGRIND) $(VALGRIND_COMMON) $(DRD_FLAGS) \
		$(DEBUG_BIN) $(VALGRIND_ARGS)
	@printf '%s\n' 'DRD: scheduler contention test'
	$(VALGRIND) $(VALGRIND_COMMON) $(DRD_FLAGS) \
		$(SCHEDULER_TEST_BIN)

valgrind: memcheck helgrind drd

help:
	@printf '%s\n' \
		'Codexion Makefile targets:' \
		'' \
		'Build and cleanup:' \
		'  make / make all        Build codexion' \
		'  make re                Rebuild from scratch' \
		'  make clean             Remove all object and analysis builds' \
		'  make fclean            Remove builds and the codexion executable' \
		''
	@printf '%b' '$(BLUE)'
	@printf '%s\n' \
		'Tests:' \
		'  make test              Run every unit and concurrency test' \
		'  make test-<name>       Run one named test' \
		'  make test-help         List every individual test target' \
		''
	@printf '%b' '$(RESET)$(RED)'
	@printf '%s\n' \
		'Debugging and compiler sanitizers:' \
		'  make debug             Build the GDB executable' \
		'  make debug-run ARGS="..."' \
		'                          Start the configured GDB session' \
		'  make asan              Run address, undefined, and leak checks' \
		'  make tsan              Run thread race checks' \
		'  make sanitizers        Run asan followed by tsan' \
		'  make sanitizer-help    Show sanitizer arguments and options' \
		'  make debug-help        Show all debugging and analysis targets' \
		'' \
		'Valgrind:' \
		'  make memcheck          Check memory access, ownership, and leaks' \
		'  make helgrind          Check races and mutex lock ordering' \
		'  make drd               Cross-check pthread synchronization' \
		'  make valgrind          Run all Valgrind workflows' \
		''
	@printf '%b' '$(RESET)'
	@printf '%s\n' \
		'  make help              Show this overview'

debug-help:
	@printf '%b' '$(RED)'
	@printf '%s\n' \
		'Debug targets:' \
		'  make debug            Build .build/debug/codexion_debug' \
		'  make debug-run ARGS="5 800 200 150 100 3 50 fifo"' \
		'                        Start GDB with coder breakpoints and helpers' \
		'  make asan             Run ASan, UBSan, and leak detection' \
		'  make tsan             Run ThreadSanitizer separately' \
		'  make sanitizers       Run both sanitizer workflows' \
		'  SANITIZER_ARGS="..."  Override sanitizer simulation arguments' \
		'  make memcheck         Check memory use and leaks' \
		'  make helgrind         Check lock ordering and data races' \
		'  make drd              Cross-check threading synchronization' \
		'  make valgrind         Run all three Valgrind checks' \
		'  VALGRIND_ARGS="..."   Override the timing-safe simulation arguments' \
		'  make debug-help       Show this help'
	@printf '%b' '$(RESET)'

$(TEST_OBJ): $(TEST_COLOR_HEADER)

$(BUILD_DIR)/tests/test_thread_ids: $(DETAILS_OBJ)

$(BUILD_DIR)/failure/%.o: src/%.c $(HEADERS) tests/failure_hooks.h
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -include tests/failure_hooks.h -c $< -o $@

$(BUILD_DIR)/tests/test_failures.o: tests/failure_hooks.h

$(BUILD_DIR)/tests/test_failures: $(BUILD_DIR)/tests/test_failures.o $(FAILURE_OBJ)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/tests/test_compile_clock: $(BUILD_DIR)/tests/test_compile_clock.o \
		$(BUILD_DIR)/src/coder_compile.o $(BUILD_DIR)/src/simulation_sync.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/tests/test_%: $(BUILD_DIR)/tests/test_%.o $(CORE_OBJ)
	$(CC) $(CFLAGS) $^ -o $@

test: $(TEST_TARGETS)

test-runtime: $(NAME)
	python3 tests/test_runtime.py ./$(NAME)

test-delivery: $(NAME) $(BUILD_DIR)/tests/test_delivery_driver
	python3 tests/test_burnout_delivery.py ./$(NAME)
	python3 tests/test_burnout_delivery.py ./$(BUILD_DIR)/tests/test_delivery_driver --calibrated

memcheck-cases: debug
	python3 tests/test_memory_cases.py $(VALGRIND) ./$(DEBUG_BIN)

memcheck-failures: $(BUILD_DIR)/tests/test_failures
	$(VALGRIND) $(VALGRIND_COMMON) $(MEMCHECK_FLAGS) $<

$(TEST_TARGETS): test-%: $(BUILD_DIR)/tests/test_%
	@./$<

test-help:
	@printf '%b' '$(BLUE)'
	@printf '%s\n' \
		'Available test targets:' \
		'  make test             Run every test' \
		'  make test-parsing     Test configuration parsing' \
		'                        Source: tests/test_parsing.c' \
		'  make test-lifecycle   Test setup, stop state, ring, and threads' \
		'                        Source: tests/test_lifecycle.c' \
		'  make test-thread_ids  Verify each coder pthread identifier' \
		'                        Source: tests/test_thread_ids.c' \
		'  make test-scheduler   Test FIFO/EDF priority heap ordering' \
		'                        Source: tests/test_scheduler.c' \
		'  make test-dongles     Test atomic acquisition and cooldown' \
		'                        Source: tests/test_dongles.c' \
		'  make test-monitor     Test start coordination and burnout detection' \
		'                        Source: tests/test_monitor.c' \
		'  make test-compile     Test compile progress state transitions' \
		'                        Source: tests/test_compile.c' \
		'  make test-compile_clock Test compile deadline clock boundaries' \
		'                        Source: tests/test_compile_clock.c' \
		'  make test-phases      Test timed debug and refactor transitions' \
		'                        Source: tests/test_phases.c'
	@printf '%s\n' \
		'  make test-completion  Check the global compile threshold' \
		'  make test-failures    Inject allocation, sync, and thread failures' \
		'  make test-delivery    Measure burnout output through a terminal' \
		'  make test-retirement  Check cycling beyond an individual target' \
		'  make memcheck-cases   Check cleanup paths with Valgrind' \
		'  make memcheck-failures Check injected failures with Valgrind'
	@printf '%b' '$(RESET)'

clean:
	rm -rf $(BUILD_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re help debug debug-run debug-help \
	asan tsan sanitizers sanitizer-help \
	memcheck helgrind drd valgrind \
	test $(TEST_TARGETS) test-runtime test-help test-delivery \
	memcheck-cases memcheck-failures
