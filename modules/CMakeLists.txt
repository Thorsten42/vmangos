GetModuleSourceList(MODULES_MODULE_LIST)

set(MODULES_PUBLIC_INCLUDES)
set(MODULES_STATIC_SOURCES)
set(MODULES_STATIC_MODULES)
set(MODULES_DYNAMIC_MODULES)
set(MODULES_DYNAMIC_PROJECTS)
set(MODULES_ENABLED_MODULES)

if(MODULES STREQUAL "dynamic")
  set(MODULES_DEFAULT_LINKAGE "dynamic")
elseif(MODULES STREQUAL "static")
  set(MODULES_DEFAULT_LINKAGE "static")
else()
  set(MODULES_DEFAULT_LINKAGE "disabled")
endif()

if(WIN32)
  set(MODULES_BUILD_RUNTIME_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/modules")
else()
  set(MODULES_BUILD_RUNTIME_DIR "${CMAKE_BINARY_DIR}/modules")
endif()

set(MODULES_INSTALL_RUNTIME_DIR "${LIBS_DIR}/modules")

# The include directories of the game library (VMaNGOS layout).
set(MODULES_COMMON_INCLUDES
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/src/scripts
  ${CMAKE_SOURCE_DIR}/src/scripts/PrecompiledHeaders
  ${CMAKE_SOURCE_DIR}/src/shared
  ${CMAKE_SOURCE_DIR}/src/framework
  ${CMAKE_SOURCE_DIR}/src/game
  ${CMAKE_SOURCE_DIR}/src/game/Mcm
  ${CMAKE_SOURCE_DIR}/src/game/AI
  ${CMAKE_SOURCE_DIR}/src/game/Anticheat
  ${CMAKE_SOURCE_DIR}/src/game/Anticheat/MovementAnticheat
  ${CMAKE_SOURCE_DIR}/src/game/Anticheat/WardenAnticheat
  ${CMAKE_SOURCE_DIR}/src/game/AuctionHouse
  ${CMAKE_SOURCE_DIR}/src/game/Battlegrounds
  ${CMAKE_SOURCE_DIR}/src/game/Chat
  ${CMAKE_SOURCE_DIR}/src/game/Database
  ${CMAKE_SOURCE_DIR}/src/game/Group
  ${CMAKE_SOURCE_DIR}/src/game/Guild
  ${CMAKE_SOURCE_DIR}/src/game/Handlers
  ${CMAKE_SOURCE_DIR}/src/game/LFG
  ${CMAKE_SOURCE_DIR}/src/game/Mail
  ${CMAKE_SOURCE_DIR}/src/game/Maps
  ${CMAKE_SOURCE_DIR}/src/game/Maps/Pool
  ${CMAKE_SOURCE_DIR}/src/game/Movement
  ${CMAKE_SOURCE_DIR}/src/game/Movement/spline
  ${CMAKE_SOURCE_DIR}/src/game/Objects
  ${CMAKE_SOURCE_DIR}/src/game/OutdoorPvP
  ${CMAKE_SOURCE_DIR}/src/game/PacketBroadcast
  ${CMAKE_SOURCE_DIR}/src/game/PlayerBots
  ${CMAKE_SOURCE_DIR}/src/game/Server
  ${CMAKE_SOURCE_DIR}/src/game/Server/Protocol
  ${CMAKE_SOURCE_DIR}/src/game/Spells
  ${CMAKE_SOURCE_DIR}/src/game/Threat
  ${CMAKE_SOURCE_DIR}/src/game/Transports
  ${CMAKE_SOURCE_DIR}/src/game/vmap
  ${CMAKE_SOURCE_DIR}/dep/include
  ${CMAKE_SOURCE_DIR}/dep/g3dlite/include
  ${CMAKE_SOURCE_DIR}/dep/recastnavigation
  ${CMAKE_SOURCE_DIR}/dep/recastnavigation/Detour
  ${CMAKE_SOURCE_DIR}/dep/recastnavigation/Detour/Include
  ${CMAKE_BINARY_DIR}
  ${CMAKE_BINARY_DIR}/src/shared
  ${OPENSSL_INCLUDE_DIR}
  ${MYSQL_INCLUDE_DIR}
  ${ZLIB_INCLUDE_DIRS}
)

function(GetModuleProjectName module variable)
  string(TOLOWER "mod_${module}" MODULE_PROJECT_NAME)
  string(REGEX REPLACE "[^a-z0-9_]" "_" MODULE_PROJECT_NAME "${MODULE_PROJECT_NAME}")
  set(${variable} "${MODULE_PROJECT_NAME}" PARENT_SCOPE)
endfunction()

function(GetModuleLoaderFunction module variable)
  string(REGEX REPLACE "[^A-Za-z0-9_]" "_" MODULE_FUNCTION_NAME "${module}")
  set(${variable} "Add${MODULE_FUNCTION_NAME}Scripts" PARENT_SCOPE)
endfunction()

function(GetModuleScopedProperty module_variable property_suffix variable)
  McmGetGlobalProperty("MCM_${module_variable}_${property_suffix}" PROPERTY_VALUE)
  set(${variable} ${PROPERTY_VALUE} PARENT_SCOPE)
endfunction()

function(ConfigureModuleLoader loader_name loader_out is_dynamic)
  set(MCM_IS_DYNAMIC_MODULE_LOADER ${is_dynamic})
  set(MCM_CURRENT_MODULE_PROJECT "${loader_name}")
  unset(MCM_MODULES_FORWARD_DECL)
  unset(MCM_MODULES_INVOKE)
  unset(MCM_MODULES_EXTRA_INCLUDES)
  unset(MCM_MODULES_EXTRA_INVOKE)

  unset(MCM_ADD_SCRIPTS_INCLUDE)
  unset(MCM_ADD_SCRIPTS_LIST)
  foreach(MODULE_NAME ${ARGN})
    ModuleNameToVariable("${MODULE_NAME}" MODULE_VARIABLE)
    GetModuleScopedProperty("${MODULE_VARIABLE}" "ADD_SCRIPTS_INCLUDE" MODULE_SCRIPT_INCLUDES)
    GetModuleScopedProperty("${MODULE_VARIABLE}" "ADD_SCRIPTS_LIST" MODULE_SCRIPT_LOADERS)
    list(APPEND MCM_ADD_SCRIPTS_INCLUDE ${MODULE_SCRIPT_INCLUDES})
    list(APPEND MCM_ADD_SCRIPTS_LIST ${MODULE_SCRIPT_LOADERS})
  endforeach()
  list(REMOVE_DUPLICATES MCM_ADD_SCRIPTS_INCLUDE)

  foreach(MCM_SCRIPT_INCLUDE ${MCM_ADD_SCRIPTS_INCLUDE})
    set(MCM_MODULES_EXTRA_INCLUDES "${MCM_MODULES_EXTRA_INCLUDES}#include \"${MCM_SCRIPT_INCLUDE}\"\n")
  endforeach()

  foreach(MCM_SCRIPT_LOADER ${MCM_ADD_SCRIPTS_LIST})
    string(REGEX REPLACE ";$" "" MCM_SCRIPT_LOADER_CALL "${MCM_SCRIPT_LOADER}")
    set(MCM_MODULES_EXTRA_INVOKE "${MCM_MODULES_EXTRA_INVOKE}    ${MCM_SCRIPT_LOADER_CALL};\n")
  endforeach()

  foreach(MODULE_NAME ${ARGN})
    GetModuleLoaderFunction("${MODULE_NAME}" MODULE_LOADER_FUNCTION)
    set(MCM_MODULES_FORWARD_DECL "${MCM_MODULES_FORWARD_DECL}void ${MODULE_LOADER_FUNCTION}();\n")
    set(MCM_MODULES_INVOKE "${MCM_MODULES_INVOKE}    ${MODULE_LOADER_FUNCTION}();\n")
  endforeach()

  set(GENERATED_LOADER "${CMAKE_CURRENT_BINARY_DIR}/generated/${loader_name}/ModulesLoader.cpp")
  # MCM module identity (mcm_module_info): the version text and the capabilities the module requires, both optional files in
  # the module folder (VERSION: first line; mcm_caps.txt: one capability name per line, # comments).
  set(MCM_MODULE_VERSION "")
  set(MCM_MODULE_REQUIRED_CAPS "")
  foreach(MODULE_NAME ${ARGN})
    set(MODULE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${MODULE_NAME}")
    if(EXISTS "${MODULE_DIR}/VERSION")
      file(STRINGS "${MODULE_DIR}/VERSION" MODULE_VERSION_LINES LIMIT_COUNT 1)
      list(GET MODULE_VERSION_LINES 0 MCM_MODULE_VERSION)
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${MODULE_DIR}/VERSION")
    endif()
    if(EXISTS "${MODULE_DIR}/mcm_caps.txt")
      file(STRINGS "${MODULE_DIR}/mcm_caps.txt" MODULE_CAP_LINES)
      foreach(MODULE_CAP ${MODULE_CAP_LINES})
        string(STRIP "${MODULE_CAP}" MODULE_CAP)
        if(NOT MODULE_CAP STREQUAL "" AND NOT MODULE_CAP MATCHES "^#")
          set(MCM_MODULE_REQUIRED_CAPS "${MCM_MODULE_REQUIRED_CAPS}    \"${MODULE_CAP}\\n\"
")
        endif()
      endforeach()
      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${MODULE_DIR}/mcm_caps.txt")
    endif()
  endforeach()

  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/ModulesLoader.cpp.in.cmake" "${GENERATED_LOADER}")
  set(${loader_out} "${GENERATED_LOADER}" PARENT_SCOPE)
endfunction()

foreach(SOURCE_MODULE ${MODULES_MODULE_LIST})
  GetPathToModuleSource("${SOURCE_MODULE}" MODULE_SOURCE_PATH)
  ModuleNameToVariable("${SOURCE_MODULE}" MODULE_VARIABLE)
  GetModuleProjectName("${SOURCE_MODULE}" MODULE_PROJECT_NAME)

  if("${${MODULE_VARIABLE}}" STREQUAL "default")
    set(MODULE_LINKAGE "${MODULES_DEFAULT_LINKAGE}")
  else()
    set(MODULE_LINKAGE "${${MODULE_VARIABLE}}")
  endif()

  if(NOT MODULE_LINKAGE STREQUAL "disabled")
    set(MCM_MODULE_CMAKE_PHASE DISCOVERY)
    set(MCM_CURRENT_MODULE "${SOURCE_MODULE}")
    set(MCM_CURRENT_MODULE_VARIABLE "${MODULE_VARIABLE}")
    set(MCM_CURRENT_MODULE_LINKAGE "${MODULE_LINKAGE}")
    McmSetUpstreamModuleNames()
    include("${CMAKE_SOURCE_DIR}/modules/${SOURCE_MODULE}/${SOURCE_MODULE}.cmake" OPTIONAL)
    McmUnsetUpstreamModuleNames()
    unset(MCM_CURRENT_MODULE_LINKAGE)
    unset(MCM_CURRENT_MODULE_VARIABLE)
    unset(MCM_CURRENT_MODULE)
    unset(MCM_MODULE_CMAKE_PHASE)

    list(APPEND MODULES_ENABLED_MODULES "${SOURCE_MODULE}")

    GetModuleScopedProperty("${MODULE_VARIABLE}" "SCRIPTS_SOURCES" MODULE_EXTRA_SCRIPT_SOURCES)
    if(MODULE_EXTRA_SCRIPT_SOURCES)
      list(REMOVE_DUPLICATES MODULE_EXTRA_SCRIPT_SOURCES)
    endif()
    GetModuleScopedProperty("${MODULE_VARIABLE}" "SCRIPTS_INCLUDE_DIRS" MODULE_EXTRA_SCRIPT_INCLUDE_DIRS)
    if(MODULE_EXTRA_SCRIPT_INCLUDE_DIRS)
      list(REMOVE_DUPLICATES MODULE_EXTRA_SCRIPT_INCLUDE_DIRS)
    endif()
  endif()

  if(NOT MODULE_LINKAGE STREQUAL "disabled")
    file(GLOB MODULE_CONFIG_DIST_FILES CONFIGURE_DEPENDS
      "${CMAKE_SOURCE_DIR}/modules/${SOURCE_MODULE}/conf/*.conf.dist")

    foreach(MODULE_CONFIG_DIST_FILE ${MODULE_CONFIG_DIST_FILES})
      CopyModuleConfig("${MODULE_CONFIG_DIST_FILE}")
    endforeach()
  endif()

  if(MODULE_LINKAGE STREQUAL "static")
    CollectModuleSourceFiles("${MODULE_SOURCE_PATH}" MODULE_SOURCE_FILES)
    CollectModuleIncludeDirectories("${MODULE_SOURCE_PATH}" MODULE_INCLUDE_DIRS)
    list(APPEND MODULES_STATIC_SOURCES ${MODULE_SOURCE_FILES})
    list(APPEND MODULES_STATIC_SOURCES ${MODULE_EXTRA_SCRIPT_SOURCES})
    list(APPEND MODULES_PUBLIC_INCLUDES ${MODULE_INCLUDE_DIRS})
    list(APPEND MODULES_PUBLIC_INCLUDES ${MODULE_EXTRA_SCRIPT_INCLUDE_DIRS})
    list(APPEND MODULES_STATIC_MODULES "${SOURCE_MODULE}")
  elseif(MODULE_LINKAGE STREQUAL "dynamic")
    CollectModuleSourceFiles("${MODULE_SOURCE_PATH}" MODULE_SOURCE_FILES)
    CollectModuleIncludeDirectories("${MODULE_SOURCE_PATH}" MODULE_INCLUDE_DIRS)
    ConfigureModuleLoader("${SOURCE_MODULE}" MODULE_DYNAMIC_LOADER ON "${SOURCE_MODULE}")

    add_library(${MODULE_PROJECT_NAME} SHARED
      ${MODULE_SOURCE_FILES}
      ${MODULE_EXTRA_SCRIPT_SOURCES}
      ${MODULE_DYNAMIC_LOADER})

    target_include_directories(${MODULE_PROJECT_NAME}
      PUBLIC
        ${MODULES_COMMON_INCLUDES}
        ${MODULE_INCLUDE_DIRS}
        ${MODULE_EXTRA_SCRIPT_INCLUDE_DIRS})

    target_compile_features(${MODULE_PROJECT_NAME} PUBLIC cxx_std_17)

    if(WIN32)
      # A dynamic module resolves every engine symbol out of the executable's import library;
      # linking the static game/shared/framework libs as well would duplicate them (LNK2005).
      target_link_libraries(${MODULE_PROJECT_NAME}
        PUBLIC
          "$<TARGET_LINKER_FILE:mangosd>")
      add_dependencies(${MODULE_PROJECT_NAME} mangosd)
      target_compile_definitions(${MODULE_PROJECT_NAME} PRIVATE MCM_MODULE_DLL)
    else()
      target_link_libraries(${MODULE_PROJECT_NAME}
        PUBLIC
          fmt)
    endif()

    set_target_properties(${MODULE_PROJECT_NAME}
      PROPERTIES
        FOLDER "modules"
        OUTPUT_NAME "${SOURCE_MODULE}"
        LIBRARY_OUTPUT_DIRECTORY "${MODULES_BUILD_RUNTIME_DIR}"
        RUNTIME_OUTPUT_DIRECTORY "${MODULES_BUILD_RUNTIME_DIR}")

    install(TARGETS ${MODULE_PROJECT_NAME}
      LIBRARY DESTINATION "${MODULES_INSTALL_RUNTIME_DIR}"
      RUNTIME DESTINATION "${MODULES_INSTALL_RUNTIME_DIR}")

    list(APPEND MODULES_DYNAMIC_MODULES ${SOURCE_MODULE})
    list(APPEND MODULES_DYNAMIC_PROJECTS ${MODULE_PROJECT_NAME})
  elseif(NOT MODULE_LINKAGE STREQUAL "disabled")
    message(FATAL_ERROR "Unknown linkage \"${MODULE_LINKAGE}\" for module ${SOURCE_MODULE}.")
  endif()
endforeach()

ConfigureModuleLoader("static" MODULE_STATIC_LOADER OFF ${MODULES_STATIC_MODULES})

add_library(modules STATIC
  ModulesScriptLoader.h
  ${MODULE_STATIC_LOADER}
  ${MODULES_STATIC_SOURCES})

target_include_directories(modules
  PUBLIC
    ${MODULES_COMMON_INCLUDES}
    ${MODULES_PUBLIC_INCLUDES})

target_link_libraries(modules
  PUBLIC
    game)

set_target_properties(modules PROPERTIES FOLDER "modules")

ProcessModuleConfigCopies(modules)

set(MCM_MODULE_CMAKE_PHASE POST_TARGETS)
foreach(SOURCE_MODULE ${MODULES_ENABLED_MODULES})
  ModuleNameToVariable("${SOURCE_MODULE}" MODULE_VARIABLE)
  if("${${MODULE_VARIABLE}}" STREQUAL "default")
    set(MCM_CURRENT_MODULE_LINKAGE "${MODULES_DEFAULT_LINKAGE}")
  else()
    set(MCM_CURRENT_MODULE_LINKAGE "${${MODULE_VARIABLE}}")
  endif()
  set(MCM_CURRENT_MODULE "${SOURCE_MODULE}")
  set(MCM_CURRENT_MODULE_VARIABLE "${MODULE_VARIABLE}")
  McmSetUpstreamModuleNames()
  if(NOT "${SOURCE_MODULE}" STREQUAL "TortoiseBots" OR NOT "${TB_CORE}" STREQUAL "mcm")
    # TB_CORE=mcm: the module ships its own core adapter (compat/mcm), so the overlay is not applied
    McmApplyUpstreamCompat()
  endif()
  include("${CMAKE_SOURCE_DIR}/modules/${SOURCE_MODULE}/${SOURCE_MODULE}.cmake" OPTIONAL)
  McmUnsetUpstreamModuleNames()
  unset(MCM_CURRENT_MODULE_VARIABLE)
  unset(MCM_CURRENT_MODULE)
  unset(MCM_CURRENT_MODULE_LINKAGE)
endforeach()
unset(MCM_MODULE_CMAKE_PHASE)

set(WORLDSERVER_DYNAMIC_MODULES_DEPENDENCIES ${MODULES_DYNAMIC_PROJECTS} PARENT_SCOPE)
set(WORLDSERVER_DYNAMIC_MODULES ${MODULES_DYNAMIC_MODULES} PARENT_SCOPE)
set(WORLDSERVER_ENABLED_MODULES ${MODULES_ENABLED_MODULES} PARENT_SCOPE)
set(MODULES_BUILD_RUNTIME_DIR "${MODULES_BUILD_RUNTIME_DIR}" PARENT_SCOPE)
