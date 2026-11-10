# .SILENT:
compiler := gcc -Wall -Werror -std=gnu23

ifndef BUILD_DIRECTORY
BUILD_DIRECTORY=build
endif


source_path := ./src
object_path := $(BUILD_DIRECTORY)/.obj
dependency_path := $(BUILD_DIRECTORY)/.dep
assembly_path := $(BUILD_DIRECTORY)/asm

compiler_flags := -I$(source_path)
linker_flags :=

source_files := $(shell find $(source_path) -name '*.c')
object_files := $(source_files:$(source_path)/%.c=$(object_path)/%.o)
dependency_files := $(source_files:$(source_path)/%.c=$(dependency_path)/%.d)
assembly_files := $(source_files:$(source_path)/%.c=$(assembly_path)/%.s)

executable := $(BUILD_DIRECTORY)/bin/helium

all: 
	make release INCLUDE_DEP=1 BUILD_DIRECTORY=$(BUILD_DIRECTORY)

asm: 
	make assembly INCLUDE_DEP=1 BUILD_DIRECTORY=$(BUILD_DIRECTORY)

debug: 
	make debug_build INCLUDE_DEP=1 BUILD_DIRECTORY=debug_$(BUILD_DIRECTORY)

test:
	make test_build INCLUDE_DEP=1 BUILD_DIRECTORY=test_$(BUILD_DIRECTORY)
	
clean:
	rm -rf $(BUILD_DIRECTORY)

release: compiler_flags+=-O3 -DNDEBUG -DNTEST
release: linker_flags+=-O3
release: $(executable)

assembly: compiler_flags+=-O3 -DNDEBUG -DNTEST
assembly: $(assembly_files)

debug_build: compiler_flags+=-ggdb -DNTEST
debug_build: linker_flags+=-ggdb
debug_build: $(executable)

test_build: compiler_flags+=-ggdb 
test_build: compiler_flags+=-ggdb
test_build: $(executable)

.PRECIOUS: $(object_files) $(dependency_files)

$(executable): $(object_files)
	mkdir -p $(@D)
	$(compiler) -o $@ $^ $(linker_flags)

ifdef INCLUDE_DEP 
-include $(dependency_files)
endif

$(object_path)/%.o: $(source_path)/%.c
	mkdir -p $(@D)
	$(compiler) -c -o $@ $< $(compiler_flags)

$(dependency_path)/%.d: $(source_path)/%.c
	mkdir -p $(@D)
	$(compiler) -o /dev/null -M -MF $@ -MT $(@:$(dependency_path)%.d=$(object_path)/%.o) $< $(compiler_flags)

$(assembly_path)/%.s: $(source_path)/%.c
	mkdir -p $(@D)
	$(compiler) -c -S -o $@ $< $(compiler_flags)
