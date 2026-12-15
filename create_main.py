#!/usr/bin/env python
# Open the file "testall.c" and overwrite the content:
import os
import glob
import re

print("Creating main file\n")

f = open("./main/main.c", "w")

f.write('#include <stdio.h>\n')
f.write('#include <string.h>\n')

src_folders = os.listdir('./src')
tests_folders = os.listdir('./tests')
# tests_folders.remove('testall') # Removing testall folder from the tests_folder list.
examples_folders = os.listdir('./examples')
# only the folders which contain benchmarks (benchmarks/ also holds the harness, scripts and results)
benchmarks_folders = sorted(d for d in os.listdir('./benchmarks') if glob.glob('benchmarks/' + d + '/benchmark_*.h'))




for folder in src_folders:
    tests = glob.glob('tests/' + folder + '/*.h')
    for t in tests:
        f.write('#include "../tests/' + folder + '/' + os.path.basename(t) + '"\n')

    examples = glob.glob('examples/' + folder + '/*.h')
    for t in examples:
        f.write('#include "../examples/' + folder + '/' + os.path.basename(t) + '"\n')
    #benchmarks
    benchmarks = glob.glob('benchmarks/' + folder + '/*.h')
    for t in benchmarks:
        f.write('#include "../benchmarks/' + folder + '/' + os.path.basename(t) + '"\n')

f.write('\n')
f.write('static void print_test_result(int result) {\n')
f.write('    if (result == 0) {\n')
f.write('        printf("PASS\\n");\n')
f.write('    } else {\n')
f.write('        printf("*** FAILED ***\\n");\n')
f.write('    }\n')
f.write('}\n\n')

f.write('\n')
f.write('static void print_example_result(int result) {\n')
f.write('    if (result == 0) {\n')
f.write('        printf("EXAMPLE ENDED SUCCESSFULLY\\n");\n')
f.write('    } else {\n')
f.write('        printf("*** EXAMPLE FAILED ***\\n");\n')
f.write('    }\n')
f.write('}\n\n')

#benchmark
f.write('\n')
f.write('static void print_benchmark_result(int result) {\n')
f.write('    if (result == 0) {\n')
f.write('        printf("BENCHMARK ENDED SUCCESSFULLY\\n");\n')
f.write('    } else {\n')
f.write('        printf("*** BENCHMARK FAILED ***\\n");\n')
f.write('    }\n')
f.write('}\n\n')

f.write('int main(int argc, char **argv) {\n')  # start main
f.write('    int16_t result = 0;\n')
f.write('    int16_t total_failed = 0;\n')
f.write('    if (argc <= 1 || (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {\n')
f.write('        printf("Constant-Time Algorithms for Crypto - follow the instruction below to use.\\n");\n')
f.write('        printf("Usage: %s <arguments>, where you select one of:\\n"\n')
f.write('               "    test-all -> To run all tests.\\n"\n')
f.write('               "    test-unit -> To run all unit tests.\\n"\n')
for folder in tests_folders:
    f.write('               "    test-unit-' + folder + ' -> To run unit tests for the module: ' + folder + '.\\n"\n')
f.write('               "    test-perf -> To run all speed tests (the benchmarks of every implementation; not part of test-all).\\n"\n')
for folder in benchmarks_folders:
    f.write('               "    test-perf-' + folder + ' -> To run speed tests for the module: ' + folder + '.\\n"\n')
f.write('               "    example-all -> To run all examples.\\n"\n')
for folder in examples_folders:
    f.write('               "    example-' + folder + ' -> To print examples for the module: ' + folder + '.\\n"\n')
#benchmarks
f.write('               "    benchmark-all -> To run all benchmarks.\\n"\n')
for folder in benchmarks_folders:
    f.write('               "    benchmark-' + folder + ' -> To print benchmarks for the module: ' + folder + '.\\n"\n')
f.write('               , argv[0]);\n')
f.write('        printf("\\n");\n')
f.write('    }\n')

for folder in examples_folders:
    f.write(
        '    if (argc > 1 && (strcmp(argv[1], "example-all") == 0 || strcmp(argv[1], "example-' + folder + '") == 0)) {\n')
    f.write('        printf("\\nEXECUTING ALL ' + folder + ' EXAMPLES: \\n");\n\n')
    examples = glob.glob('examples/' + folder + '/*.h')
    for t in examples:
        example_name = os.path.basename(t)
        f.write('        printf("\\n===== ' + example_name + ' Examples ===== \\n\\n");\n\n')
        example_content = open('./examples/' + folder + '/' + example_name, "r")
        str = example_content.read()
        examples = [re.search('example_(.+?);', line).group(0)[0:-3] for line in str.split('\n') if 'example_' in line]
        for example in examples:
            f.write('        printf("\\nExecuting ' + example + '... ");\n')
            f.write('        result = (int16_t) ' + example + '();\n')
            f.write('        total_failed += result;\n')
            f.write('        print_example_result(result);\n\n')
    f.write('    }\n\n')

for folder in tests_folders:
    f.write(
        '    if (argc > 1 && (strcmp(argv[1], "test-all") == 0 || strcmp(argv[1], "test-unit") == 0 || strcmp(argv[1], "test-unit-' + folder + '") == 0)) {\n')
    f.write('        printf("\\nEXECUTING ALL ' + folder + ' TESTS: \\n");\n\n')
    tests = glob.glob('tests/' + folder + '/*.h')
    for t in tests:
        test_name = os.path.basename(t)
        f.write('        printf("\\n===== ' + test_name + ' Tests ===== \\n\\n");\n\n')
        test_content = open('./tests/' + folder + '/' + test_name, "r")
        str = test_content.read()
        tests = [re.search('test_(.+?);', line).group(0)[0:-3] for line in str.split('\n') if 'test_' in line]
        for test in tests:
            f.write('        printf("Executing ' + test + '... ");\n')
            f.write('        result = (int16_t) ' + test + '();\n')
            f.write('        total_failed += result;\n')
            f.write('        print_test_result(result);\n\n')
    f.write('    }\n\n')

#benchmarks
for folder in benchmarks_folders:
    f.write(
        '    if (argc > 1 && (strcmp(argv[1], "benchmark-all") == 0 || strcmp(argv[1], "benchmark-' + folder + '") == 0\n'
        '            || strcmp(argv[1], "test-perf") == 0 || strcmp(argv[1], "test-perf-' + folder + '") == 0)) {\n')
    f.write('        printf("\\nEXECUTING ALL ' + folder + ' BENCHMARKS: \\n");\n\n')
    benchmarks = glob.glob('benchmarks/' + folder + '/*.h')
    for t in benchmarks:
        benchmark_name = os.path.basename(t)
        f.write('        printf("\\n===== ' + benchmark_name + ' Benchmarks ===== \\n\\n");\n\n')
        benchmark_content = open('./benchmarks/' + folder + '/' + benchmark_name, "r")
        str = benchmark_content.read()
        benchmarks = [re.search('benchmark_(.+?);', line).group(0)[0:-3] for line in str.split('\n') if 'benchmark_' in line]
        for benchmark in benchmarks:
            f.write('        printf("\\nExecuting ' + benchmark + '... ");\n')
            f.write('        result = (int16_t) ' + benchmark + '();\n')
            f.write('        total_failed += result;\n')
            f.write('        print_benchmark_result(result);\n\n')
    f.write('    }\n\n')

f.write('    if (total_failed > 0) {\n')
f.write('        printf("\\n=== OVERALL SCORE: %d FAILURES ===\\n", total_failed);\n')
f.write('    } else {\n')
f.write('        printf("\\n=== OVERALL SCORE: NO FAILURES === \\n");\n')
f.write('    }\n')
f.write('    return 0;\n')

f.write('}\n')  # close main

f.close()
