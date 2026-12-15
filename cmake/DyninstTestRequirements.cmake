# The requirements tests name in dyninst_add_test(... REQUIRES ...). See
# DyninstAddTest.cmake. Each condition is evaluated where the test is added.
#
# DyninstCommonTestRequirements.cmake, from Dyninst, defines the ones every Dyninst
# repository can use: test_binaries, dynamic, static_exe, codegen:<arch>, host:<arch>
# and native. The ones below are this repository's own.

include_guard(GLOBAL)

include(DyninstAddTest)
include(DyninstCommonTestRequirements)

dyninst_test_requirement(
  static_rewrite
  WHEN NOT DYNINST_CODEGEN_ARCH_AARCH64
  REASON "Dyninst cannot rewrite static executables for aarch64"
)
