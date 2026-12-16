# Optional CMake hooks for mod-lab.
#
# Most modules do not need custom CMake here. Source files under src/ are discovered automatically,
# conf/*.conf.dist files are copied automatically, and Addmod_labScripts() is invoked by the
# generated module loader.
#
# This file is included twice:
#   MCM_MODULE_CMAKE_PHASE=DISCOVERY
#   MCM_MODULE_CMAKE_PHASE=POST_TARGETS
#
# Use MCM_* helpers for compatibility with this core's module system. Do not use AzerothCore AC_* names.

if(MCM_MODULE_CMAKE_PHASE STREQUAL "DISCOVERY")
  # Example for legacy-style extra script sources:
  # MCM_ADD_SCRIPTS("${CMAKE_CURRENT_LIST_DIR}/src/legacy")
  # MCM_ADD_SCRIPT_LOADER(mod_lab "legacy_loader.h")
endif()
