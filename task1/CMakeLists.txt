cmake_minimum_required(VERSION 3.10)
project(assignment C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall")

add_executable(question_a_test src/question_a_test.c src/question_a.c)
add_executable(question_b src/question_b.c src/question_a.c)
