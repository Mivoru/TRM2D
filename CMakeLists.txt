
cmake_minimum_required(VERSION 2.8)
option(BUILD_LIBRARY "Build shared library instead of executable" OFF)

project(trm)

set (PHREEQCRM_PATH "c:\\Trmkl\\phreeqcrm-3.6.2-15100\\out\\install\\x64-Debug")
set (ARMADILLO_INCLUDE_DIRS "c:/Trmkl/armadillo-10.2.1/out/install/x64-Debug/include")
set (BLAS_LIBRARIES "c:/Trmkl/lapack/cbia.lib.blas.dyn.rel.x64.12.lib")
set (LAPACK_LIBRARIES "c:/Trmkl/lapack/cbia.lib.lapack.dyn.rel.x64.12.lib")
# set (BLAS_LIBRARIES "c:/Trmkl/armadillo-10.2.1/examples/lib_win64/libopenblas.lib")
# set (LAPACK_LIBRARIES "c:/Trmkl/armadillo-10.2.1/examples/lib_win64/libopenblas.lib")

file(GLOB TRM_SRC
    "trm.cpp"
    "trm.h"
    "trm_module.cpp"
    "trm_trans.cpp"
    "trm_react.cpp"
    "trm_inout.cpp"
    "trm_inout.h"
    "trm_main.cpp"
    "tinyxml2.cpp"
)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
if (NOT ARMADILLO_INCLUDE_DIRS)
    find_package(Armadillo)
elseif(NOT IS_ABSOLUTE ${ARMADILLO_INCLUDE_DIRS})
    set(ARMADILLO_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/${ARMADILLO_INCLUDE_DIRS}")
endif()
if (NOT BLAS_LIBRARIES)
    find_package(BLAS)
elseif(NOT IS_ABSOLUTE ${BLAS_LIBRARIES})
    set(BLAS_LIBRARIES "${CMAKE_SOURCE_DIR}/${BLAS_LIBRARIES}")
endif()
if (NOT LAPACK_LIBRARIES)
    find_package(LAPACK)
elseif(NOT IS_ABSOLUTE ${LAPACK_LIBRARIES})
    set(LAPACK_LIBRARIES "${CMAKE_SOURCE_DIR}/${LAPACK_LIBRARIES}")
endif()
if(NOT IS_ABSOLUTE ${PHREEQCRM_PATH})
    set(PHREEQCRM_PATH "${CMAKE_CURRENT_SOURCE_DIR}/${PHREEQCRM_PATH}")
endif()
set(CMAKE_INSTALL_RPATH "${PHREEQCRM_PATH}/lib")

include_directories(${ARMADILLO_INCLUDE_DIRS})
include_directories("${PHREEQCRM_PATH}/include")
if (BUILD_LIBRARY)
    add_library(${PROJECT_NAME} SHARED ${TRM_SRC})
else()
    add_executable(${PROJECT_NAME} ${TRM_SRC})
endif()
if (UNIX)
    set(LIBRARY_EXTENSION "so")
else()
    set(LIBRARY_EXTENSION "a")
endif()
target_link_libraries(${PROJECT_NAME} "${PHREEQCRM_PATH}/lib/PhreeqcRMd.lib")
target_link_libraries(${PROJECT_NAME} ${LAPACK_LIBRARIES})
# target_link_libraries(${PROJECT_NAME} gfortran quadmath -fopenmp)
target_link_libraries(${PROJECT_NAME} ${BLAS_LIBRARIES})
if (ARMADILLO_LIBRARIES)
    if(NOT IS_ABSOLUTE ${ARMADILLO_LIBRARIES})
        set(ARMADILLO_LIBRARIES "${CMAKE_SOURCE_DIR}/${ARMADILLO_LIBRARIES}")
    endif()
	target_link_libraries(${PROJECT_NAME} ${ARMADILLO_LIBRARIES})
endif()

install(TARGETS ${PROJECT_NAME} DESTINATION "bin/trm")
install(FILES TRMexample_1d.xml DESTINATION "bin/trm")
install(DIRECTORY DESTINATION "bin/trm/Log")
install(DIRECTORY DESTINATION "bin/trm/Results")
install(DIRECTORY DESTINATION "bin/trm/Results/transport")
install(DIRECTORY DESTINATION "bin/trm/Results/reaction")
install(FILES inputs/phreeqc.dat inputs/bc_amd.phr inputs/bc_domain2.phr inputs/domain3.phr DESTINATION "bin/trm/inputs")
