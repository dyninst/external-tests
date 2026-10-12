project(dyninstAPI_discovered_function_names)

# The assembly is x86_64, so the library and the mutatee are built only there;
# REQUIRES host:x86_64 below makes the tests skip elsewhere.
if(DYNINST_HOST_ARCH_X86_64)
  enable_language(ASM)

  # Hand-written, because a compiler always gives a function a function symbol.
  # The functions asm_entry calls have a plain label or no symbol at all.
  dyninst_add_library(discovered_names_asm SHARED asmlib.S)
  # CMake has no rule for linking a shared library out of ASM alone.
  set_target_properties(discovered_names_asm PROPERTIES OUTPUT_NAME asm LINKER_LANGUAGE C)

  dyninst_add_executable(discovered_names_mutatee mutatee.c)
  set_target_properties(discovered_names_mutatee PROPERTIES OUTPUT_NAME mutatee)
  target_link_libraries(discovered_names_mutatee PRIVATE discovered_names_asm)
  # Lets the mutatee run by hand from here.  Dyninst doesn't use it to find
  # libasm.so; the test puts this directory on LD_LIBRARY_PATH for that.
  set_target_properties(
    discovered_names_mutatee
    PROPERTIES BUILD_WITH_INSTALL_RPATH TRUE INSTALL_RPATH "$ORIGIN"
  )
endif()

dyninst_add_test_executable(
  discovered_names_test
  SOURCE_FILES discovered_names_test.cpp
  DEPS Dyninst::dyninstAPI
  DEFINES ARTIFACT_DIR="${CMAKE_CURRENT_BINARY_DIR}"
  REQUIRES host:x86_64
)
if(TARGET discovered_names_test)
  add_dependencies(discovered_names_test discovered_names_mutatee discovered_names_asm)
endif()

# Neither scenario writes or runs anything.
foreach(_s ordinary excluded)
  # The test doesn't need the runtime library, but BPatch's constructor prints
  # a warning without it.
  dyninst_add_test(
    dyninstAPI_discovered_names_${_s}
    COMMAND discovered_names_test ${_s}
    REQUIRES host:x86_64
    PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
      ENVIRONMENT "DYNINSTAPI_RT_LIB=$<TARGET_FILE:Dyninst::dyninstAPI_RT>"
  )
endforeach()
