# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.13.1)
set(BOARD_ROOT ${CMAKE_CURRENT_LIST_DIR}/out_of_tree_boards)
include($ENV{ZEPHYR_BASE}/cmake/app/boilerplate.cmake NO_POLICY_SCOPE)
project(ecfw)

include(${CMAKE_CURRENT_LIST_DIR}/app/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/boards/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/microchip/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/winbond/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/gigadevice/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/misc/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/shell/CMakeLists.txt)
include(${CMAKE_CURRENT_LIST_DIR}/utilities/CMakeLists.txt)

if(CONFIG_BOARD_MEC1723_PHXMAYANLILAC)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/microchip/CMakeLists.txt)
endif()

if(CONFIG_BOARD_MEC1723_STXMAPLE)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/microchip/CMakeLists.txt)
endif()

if(CONFIG_BOARD_MEC1723_STXBIRMANPLUS)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/microchip/CMakeLists.txt)
endif()

if(CONFIG_BOARD_NPCX4MNX_STXBIRMANPLUS)
include(${CMAKE_CURRENT_LIST_DIR}/drivers/nuvoton/CMakeLists.txt)
endif()

# The external static library that we are linking with does not know
# how to build for this platform so we export all the flags used in
# this zephyr build to the external build system.
#
# Other external build systems may be self-contained enough that they
# do not need any build information from zephyr. Or they may be
# incompatible with certain zephyr options and need them to be
# filtered out.
zephyr_get_include_directories_for_lang_as_string(       C includes)
zephyr_get_system_include_directories_for_lang_as_string(C system_includes)
zephyr_get_compile_definitions_for_lang_as_string(       C definitions)
zephyr_get_compile_options_for_lang_as_string(           C options)

set(external_project_cflags
  "${includes} ${definitions} ${options} ${system_includes}"
  )

include(ExternalProject)

# Add an external project to be able download and build the third
# party library. In this case downloading is not necessary as it has
# been committed to the repository.
set(mylib_src_dir   ${CMAKE_CURRENT_SOURCE_DIR}/libamd)
set(mylib_build_dir ${CMAKE_CURRENT_BINARY_DIR}/libamd)
set(mylib_include   ${CMAKE_CURRENT_LIST_DIR}/include/)

set(MYLIB_LIB_DIR     ${CMAKE_CURRENT_SOURCE_DIR}/libamd/lib)
set(MYLIB_INCLUDE_DIR ${mylib_src_dir}/include)

if(CMAKE_GENERATOR STREQUAL "Unix Makefiles")
# https://www.gnu.org/software/make/manual/html_node/MAKE-Variable.html
set(submake "$(MAKE)")
else() # Obviously no MAKEFLAGS. Let's hope a "make" can be found somewhere.
set(submake "make")
endif()

ExternalProject_Add(
 	 	  amdex2lib_project                 # Name for custom target
 	 	  PREFIX     ${mylib_src_dir} # Root dir for entire project
 	 	  SOURCE_DIR ${mylib_src_dir}
 	 	  BINARY_DIR ${mylib_src_dir} # This particular build system is invoked from the root
 	 	  CONFIGURE_COMMAND ""    # Skip configuring the project, e.g. with autoconf
 	 	  BUILD_COMMAND
 	 	  ${submake}
 	 	  PREFIX=${mylib_src_dir}
 	 	  INCDIRS=${mylib_include}
 	 	  CC=${CMAKE_C_COMPILER}
 	 	  AR=${CMAKE_AR}
 	 	  CFLAGS=${external_project_cflags}
 	 	  INSTALL_COMMAND ""      # This particular build system has no install command
 	 	  BUILD_BYPRODUCTS ${MYLIB_LIB_DIR}/libamdex2.a
 	 	  )

# Create a wrapper CMake library that our app can link with
add_library(amdlib_lib STATIC IMPORTED GLOBAL)
add_dependencies(
  amdlib_lib
  amdlib_project
  )
set_target_properties(amdlib_lib PROPERTIES IMPORTED_LOCATION             ${MYLIB_LIB_DIR}/libamd.a)
set_target_properties(amdlib_lib PROPERTIES INTERFACE_INCLUDE_DIRECTORIES ${MYLIB_INCLUDE_DIR})
target_link_libraries(app PUBLIC amdlib_lib)

add_library(amdex2lib_lib STATIC IMPORTED GLOBAL)
 	 	add_dependencies(
 	 	  amdex2lib_lib
 	 	  amdex2lib_project
 	 	  )
 	 	set_target_properties(amdex2lib_lib PROPERTIES IMPORTED_LOCATION             ${MYLIB_LIB_DIR}/libamdex2.a)
 	 	set_target_properties(amdex2lib_lib PROPERTIES INTERFACE_INCLUDE_DIRECTORIES ${MYLIB_INCLUDE_DIR})
 	 	target_link_libraries(app PUBLIC amdex2lib_lib)


#Note : The target named "app" is the target name expected by Zephyr RTOS
include_directories(ecfw_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

zephyr_compile_options(-Werror)
#zephyr_linker_sources(SECTIONS linker/custom-sections.ld)

