project(stackwalk)

dyninst_add_executable(stackwalk_includes includes.cpp)
target_link_libraries(stackwalk_includes PRIVATE Dyninst::stackwalk)
