# Build of the material of the exercises.
#
#   make                 compile the code of the exercises, their tests and their programs
#   make check           the same, then run the tests
#   make SOLUTIONS=1 check   the same with the corrections: a file of ../exercises_solutions/<series>/
#                        replaces the file of the same name of this folder
#   make clean
#
# variables: CC (default cc), CFLAGS (default -O2 -g), BUILD (output directory)
# example:   make CFLAGS="-O1 -g -fsanitize=address,undefined" BUILD=build/sanitizer check
#
# <series>/*.c               code of the exercises, compiled with the library of the book (../src)
# <series>/tests/test_*.c    one program for each test; it returns 0 when the test passes
# <series>/programs/*.c      stand-alone programs (measurement tools), compiled and not run

CC ?= cc
CFLAGS ?= -O2 -g
WARNINGS := -Wall -Wextra
SOLUTIONS ?= 0
SOL := ../exercises_solutions

ifeq ($(SOLUTIONS),1)
BUILD ?= $(SOL)/build/native
INCLUDES := -I.. -I. -I$(SOL)
else
BUILD ?= build/native
INCLUDES := -I.. -I.
endif

LIB_SRC := $(sort $(wildcard */*.c))
TEST_SRC := $(sort $(wildcard */tests/test_*.c))
PROGRAM_SRC := $(sort $(wildcard */programs/*.c))
ifeq ($(SOLUTIONS),1)
# a file of the corrections replaces the file of the same name; the other files of the corrections are added
replace = $(foreach s,$(1),$(if $(wildcard $(SOL)/$(s)),$(SOL)/$(s),$(s))) \
          $(filter-out $(addprefix $(SOL)/,$(1)),$(sort $(wildcard $(SOL)/$(2))))
LIB_SRC := $(call replace,$(LIB_SRC),*/*.c)
TEST_SRC := $(call replace,$(TEST_SRC),*/tests/test_*.c)
PROGRAM_SRC := $(call replace,$(PROGRAM_SRC),*/programs/*.c)
endif

BOOK_SRC := $(sort $(wildcard ../src/*/*.c))
object = $(BUILD)/obj/$(subst /,_,$(patsubst ../%,%,$(basename $(1)))).o
LIB_OBJ := $(foreach s,$(LIB_SRC),$(call object,$(s)))
BOOK_OBJ := $(foreach s,$(BOOK_SRC),$(call object,$(s)))
TESTS := $(foreach s,$(TEST_SRC),$(BUILD)/$(notdir $(basename $(s))))
PROGRAMS := $(foreach s,$(PROGRAM_SRC),$(BUILD)/$(notdir $(basename $(s))))

all: $(TESTS) $(PROGRAMS)

define compile
$(call object,$(1)): $(1) $(wildcard */*.h) $(wildcard $(SOL)/*/*.h)
	@mkdir -p $$(dir $$@)
	$(CC) $(CFLAGS) $(2) $(INCLUDES) -c $$< -o $$@
endef
$(foreach s,$(LIB_SRC),$(eval $(call compile,$(s),$(WARNINGS))))
# the library of the book is compiled with the same flags, without the warnings (it has its own build)
$(foreach s,$(BOOK_SRC),$(eval $(call compile,$(s),)))

define link
$(BUILD)/$(notdir $(basename $(1))): $(1) $(LIB_OBJ) $(BOOK_OBJ) $(wildcard */tests/*.h)
	@mkdir -p $$(dir $$@)
	$(CC) $(CFLAGS) $(WARNINGS) $(INCLUDES) $$< $(LIB_OBJ) $(BOOK_OBJ) -lm -o $$@
endef
$(foreach s,$(TEST_SRC) $(PROGRAM_SRC),$(eval $(call link,$(s))))

check: all
	@status=0; for t in $(TESTS); do case $$t in /*) $$t || status=1;; *) ./$$t || status=1;; esac; done; \
	if [ $$status = 0 ]; then echo "all the tests passed ($(words $(TESTS)) programs)"; else echo "SOME TESTS FAILED"; fi; exit $$status

clean:
	rm -rf "$(BUILD)/obj" $(TESTS) $(PROGRAMS)

.PHONY: all check clean
