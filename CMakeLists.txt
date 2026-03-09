cmake_minimum_required(VERSION 3.20)

project(libfpx VERSION 1.3.1 LANGUAGES C CXX)

include(CheckIncludeFileCXX)
include(TestBigEndian)
include(GNUInstallDirs)

option(BUILD_SHARED_LIBS "Build shared libraries" ON)

if(WIN32 AND BUILD_SHARED_LIBS)
  set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 98)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(FPX_PUBLIC_HEADERS
  ${CMAKE_CURRENT_SOURCE_DIR}/flashpix.h
  ${CMAKE_CURRENT_SOURCE_DIR}/fpx.h
  ${CMAKE_CURRENT_SOURCE_DIR}/fpxattributes.h
  ${CMAKE_CURRENT_SOURCE_DIR}/fpxlib.h
)

set(FPX_SOURCES
  basics/a_file.cpp
  basics/b_string.cpp
  basics/color.cpp
  basics/common_b.cpp
  basics/debug.cpp
  basics/filename.cpp
  basics/geometry.cpp
  basics/graphic.cpp
  fpx/buffdesc.cpp
  fpx/coltwist.cpp
  fpx/f_fpxio.cpp
  fpx/f_fpxvw.cpp
  fpx/filter.cpp
  fpx/fpxformt.cpp
  fpx/fpximgvw.cpp
  fpx/fpxlib.cpp
  fpx/fpxlibio.cpp
  fpx/fpxutils.cpp
  fpx/imginfio.cpp
  fpx/pres_fpx.cpp
  fpx/ptil_fpx.cpp
  jpeg/chen_dct.c
  jpeg/dbuffer.c
  jpeg/decoder.c
  jpeg/dectile.c
  jpeg/dhuff.c
  jpeg/djpeg.c
  jpeg/dllmain.c
  jpeg/dparser.c
  jpeg/dscan.c
  jpeg/ebuffer.c
  jpeg/enctile.c
  jpeg/eparser.c
  jpeg/fpxmem.c
  jpeg/huffman.c
  jpeg/mcu2rast.c
  jpeg/process.c
  jpeg/public.c
  jpeg/tables.c
  jpeg/win_dct.c
  jpeg/winograd.c
  ole/gen_guid.cpp
  ole/oleclink.cpp
  ole/olecore.cpp
  ole/olefiles.cpp
  ole/olehstrm.cpp
  ole/oleprop.cpp
  ole/oleprops.cpp
  ole/olestats.cpp
  ole/olestorg.cpp
  ole/olestrm.cpp
  oless/ascii.cxx
  oless/cdocfile.cxx
  oless/chinst.cxx
  oless/dffuncs.cxx
  oless/dfiter.cxx
  oless/dfstream.cxx
  oless/difat.cxx
  oless/dir.cxx
  oless/dirp.cxx
  oless/docfile.cxx
  oless/entry.cxx
  oless/expdf.cxx
  oless/expiter.cxx
  oless/expst.cxx
  oless/fat.cxx
  oless/funcs.cxx
  oless/header.cxx
  oless/iter.cxx
  oless/mem.cxx
  oless/msf.cxx
  oless/msfiter.cxx
  oless/mstream.cxx
  oless/page.cxx
  oless/refilb.cxx
  oless/rexpdf.cxx
  oless/sstream.cxx
  oless/storage.cxx
  oless/time.cxx
  oless/vect.cxx
  ri_image/compress.cpp
  ri_image/corr_lut.cpp
  ri_image/cp32to24.cpp
  ri_image/cp_jpeg.cpp
  ri_image/fn_srch.cpp
  ri_image/matrix.cpp
  ri_image/ph_image.cpp
  ri_image/pimgfile.cpp
  ri_image/pr_level.cpp
  ri_image/priimage.cpp
  ri_image/ptile.cpp
  ri_image/ri_page.cpp
  ri_image/ri_sys.cpp
  ri_image/viewimg.cpp
)

if(NOT MSVC)
  list(APPEND FPX_SOURCES oless/wchar.c)
endif()

check_include_file_cxx("wchar.h" HAVE_WCHAR_H)
check_include_file_cxx("sys/statfs.h" HAVE_SYS_STATFS_H)
check_include_file_cxx("sys/statvfs.h" HAVE_SYS_STATVFS_H)
check_include_file_cxx("sys/time.h" HAVE_SYS_TIME_H)
check_include_file_cxx("sys/param.h" HAVE_SYS_PARAM_H)
check_include_file_cxx("sys/mount.h" HAVE_SYS_MOUNT_H)
check_include_file_cxx("unistd.h" HAVE_UNISTD_H)

set(HAVE_DLFCN_H 0)
set(HAVE_INTTYPES_H 1)
set(HAVE_MEMORY_H 1)
set(HAVE_STDINT_H 1)
set(HAVE_STDLIB_H 1)
set(HAVE_STRINGS_H 1)
set(HAVE_STRING_H 1)
set(HAVE_SYS_STAT_H 1)
set(HAVE_SYS_TYPES_H 1)
set(PACKAGE "libfpx")
set(PACKAGE_BUGREPORT "http://www.imagemagick.org")
set(PACKAGE_NAME "libfpx")
set(PACKAGE_STRING "libfpx ${PROJECT_VERSION}")
set(PACKAGE_TARNAME "libfpx")
set(PACKAGE_URL "http://www.imagemagick.org")
set(PACKAGE_VERSION "${PROJECT_VERSION}")
set(STDC_HEADERS 1)
set(VERSION "${PROJECT_VERSION}")
set(_ALL_SOURCE 1)
set(_GNU_SOURCE 1)
set(_POSIX_PTHREAD_SEMANTICS 1)
set(_TANDEM_SOURCE 1)
set(__EXTENSIONS__ 1)

test_big_endian(WORDS_BIGENDIAN)

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/fpxlib-config.h.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/fpxlib-config.h
)

add_library(fpx ${FPX_SOURCES})
add_library(libfpx::fpx ALIAS fpx)

target_include_directories(fpx
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/basics>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/fpx>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/jpeg>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/ole>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/oless>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/oless/h>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/ri_image>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if(WIN32)
  target_compile_definitions(fpx PRIVATE _WINDOWS WIN32_LEAN_AND_MEAN NOMINMAX STRICT)
else()
  target_compile_definitions(fpx PRIVATE _UNIX)
endif()

if(MSVC)
  target_compile_definitions(fpx PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
endif()

set_target_properties(fpx PROPERTIES
  OUTPUT_NAME fpx
  PUBLIC_HEADER "${FPX_PUBLIC_HEADERS}"
)

install(TARGETS fpx
  EXPORT libfpxTargets
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/fpxlib-config.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT libfpxTargets
  NAMESPACE libfpx::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libfpx
)

if(WIN32)
  set(FPX_TOOL_SOURCES ${FPX_SOURCES})
  list(REMOVE_ITEM FPX_TOOL_SOURCES jpeg/dllmain.c)

  add_executable(fpx2bmp
    samples/fpx2bmp.cpp
    ${FPX_TOOL_SOURCES}
  )

  target_include_directories(fpx2bmp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/basics
    ${CMAKE_CURRENT_SOURCE_DIR}/fpx
    ${CMAKE_CURRENT_SOURCE_DIR}/jpeg
    ${CMAKE_CURRENT_SOURCE_DIR}/ole
    ${CMAKE_CURRENT_SOURCE_DIR}/oless
    ${CMAKE_CURRENT_SOURCE_DIR}/oless/h
    ${CMAKE_CURRENT_SOURCE_DIR}/ri_image
    ${CMAKE_CURRENT_BINARY_DIR}
  )

  target_compile_definitions(fpx2bmp PRIVATE _WINDOWS WIN32_LEAN_AND_MEAN NOMINMAX STRICT)

  if(MSVC)
    target_compile_definitions(fpx2bmp PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
  endif()
endif()
