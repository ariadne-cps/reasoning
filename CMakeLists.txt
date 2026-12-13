cmake_minimum_required(VERSION 3.15)
project(AriadneReasoning VERSION 3.0)

option(WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(BUILD_PYTHON_BINDINGS "Build Python bindings" ON)

if(NOT TARGET ariadne-build)
    find_package(Git REQUIRED)
    # Keep initial Build checkout messages in English.
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env "LC_ALL=C"
                "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}"
                submodule update --init -- ss/bui
        RESULT_VARIABLE _result)
    if(_result)
        message(FATAL_ERROR "Cannot initialize Build submodule")
    endif()
    include("${CMAKE_CURRENT_SOURCE_DIR}/ss/bui/cmake/ProjectOptions.cmake")
endif()


require_same_dependency_commit(Build CHAINS
    "build" "evolution|build" "smt|build" "sat|build" "paving|build" "neuro-symbolic|build" "stl|build")
require_same_dependency_commit(EquationSolving CHAINS
    "evolution|equation-solving" "smt|equation-solving")
require_same_dependency_commit(Cdcl CHAINS
    "smt|cdcl" "sat|cdcl")
require_same_dependency_commit(Symbolic CHAINS
    "evolution|system|hybrid|symbolic"
    "evolution|expression-set|symbolic"
    "evolution|drawing|labelled|symbolic"
    "smt|symbolic"
    "neuro-symbolic|expression-set|symbolic"
    "stl|symbolic")
require_same_dependency_commit(ExpressionSet CHAINS
    "evolution|expression-set" "neuro-symbolic|expression-set")
require_same_dependency_commit(NeuralFunction CHAINS
    "evolution|system|neural-function" "neuro-symbolic|neural-function")
require_same_dependency_commit(Bdd CHAINS
    "paving|bdd"
    "sat|bdd")
require_same_dependency_commit(ConstraintSolving CHAINS
    "evolution|expression-set|set|constraint-solving"
    "smt|constraint-solving")
require_same_dependency_commit(Logging CHAINS
    "evolution|integration|logging" "benchmarking|logging")

ariadne_setup_module(reasoning)
