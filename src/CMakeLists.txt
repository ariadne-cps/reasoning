add_library(REASONING_SRC OBJECT
    reachability_analyser.cpp
    hybrid_reachability_analyser.cpp
    hybrid_augmented_paving_adapter.cpp
    hybrid_augmented_paving_value.cpp
    hybrid_grid.cpp
    labelled_paving_value.cpp
    labelled_augmented_paving_value_drawing.cpp
    paving_drawing.cpp
    hybrid_paving.cpp
    hybrid_augmented_paving_orbit.cpp
    augmented_paving_orbit.cpp
    enclosure_augmented_paving.cpp
    parallel_reachability.cpp
    stl_orbit.cpp
    time_partition.cpp
)
target_include_directories(REASONING_SRC PRIVATE "${PROJECT_SOURCE_DIR}/include/reasoning")
