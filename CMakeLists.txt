cmake_minimum_required(VERSION 3.18)
project(SmartPortfolio VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SP_BUILD_GUI "Build GTK4 + Cairo desktop GUI application" ON)

# Help pkg-config discover Homebrew packages on macOS Apple Silicon / Intel
if(APPLE)
    set(ENV{PKG_CONFIG_PATH} "/opt/homebrew/lib/pkgconfig:/usr/local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
endif()

find_package(PkgConfig QUIET)
set(SP_HAS_GTK4 OFF)
set(SP_HAS_CAIRO OFF)

if(PkgConfig_FOUND)
    pkg_check_modules(CAIRO QUIET IMPORTED_TARGET cairo)
    if(CAIRO_FOUND)
        set(SP_HAS_CAIRO ON)
    endif()
    if(SP_BUILD_GUI)
        pkg_check_modules(GTK4 QUIET IMPORTED_TARGET gtk4)
        if(GTK4_FOUND)
            set(SP_HAS_GTK4 ON)
        endif()
    endif()
endif()

set(SP_CORE_SOURCES
    src/core/status.c
    src/core/memory_tracker.c
    src/core/bitset.c
    src/core/algo_trace.c
    src/models/asset.c
    src/models/price_data.c
    src/models/portfolio_result.c
    src/algorithms/knapsack_dp.c
    src/algorithms/fractional_knapsack.c
    src/algorithms/greedy_01.c
    src/algorithms/kadane.c
    src/algorithms/divide_conquer.c
    src/algorithms/merge_sort.c
    src/algorithms/quick_sort.c
    src/algorithms/algo_catalog.c
    src/benchmark/timer.c
    src/benchmark/benchmark.c
    src/data/prng.c
    src/data/generator.c
    src/data/csv_reader.c
    src/data/exporter.c
)

add_library(smartportfolio_core STATIC ${SP_CORE_SOURCES})
target_include_directories(smartportfolio_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(smartportfolio_core PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(smartportfolio_core PUBLIC m)

if(SP_HAS_CAIRO)
    target_compile_definitions(smartportfolio_core PUBLIC SP_HAVE_CAIRO=1)
    target_link_libraries(smartportfolio_core PUBLIC PkgConfig::CAIRO)
endif()

# CLI Benchmark & Verification Runner (pure C17, zero UI dependency)
add_executable(smartportfolio_bench src/benchmark/bench_cli.c)
target_link_libraries(smartportfolio_bench PRIVATE smartportfolio_core)
target_compile_options(smartportfolio_bench PRIVATE -Wall -Wextra -Wpedantic)

# GTK4 + Cairo Desktop Application
if(SP_BUILD_GUI AND SP_HAS_GTK4 AND SP_HAS_CAIRO)
    set(SP_UI_SOURCES
        src/ui/main.c
        src/ui/app_state.c
        src/ui/theme.c
        src/ui/responsive.c
        src/ui/charts.c
        src/ui/explain_dialog.c
        src/ui/dashboard_view.c
        src/ui/portfolio_view.c
        src/ui/profit_view.c
        src/ui/sorting_view.c
        src/ui/benchmark_view.c
        src/ui/data_view.c
        src/ui/guide_view.c
        src/ui/main_window.c
    )
    add_executable(smartportfolio ${SP_UI_SOURCES})
    target_link_libraries(smartportfolio PRIVATE smartportfolio_core PkgConfig::GTK4 PkgConfig::CAIRO)
    target_compile_definitions(smartportfolio PRIVATE
        SP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    target_compile_options(smartportfolio PRIVATE -Wall -Wextra)
else()
    message(WARNING "GTK4/Cairo not found or SP_BUILD_GUI=OFF: skipping GUI target 'smartportfolio'.")
endif()

# Unit Tests (CTest)
enable_testing()

function(sp_add_test name src)
    add_executable(${name} ${src})
    target_link_libraries(${name} PRIVATE smartportfolio_core)
    target_compile_definitions(${name} PRIVATE SP_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

sp_add_test(test_knapsack tests/test_knapsack.c)
sp_add_test(test_greedy tests/test_greedy.c)
sp_add_test(test_kadane tests/test_kadane.c)
sp_add_test(test_divide_conquer tests/test_divide_conquer.c)
sp_add_test(test_sorting tests/test_sorting.c)
sp_add_test(test_data_benchmark tests/test_data_benchmark.c)
