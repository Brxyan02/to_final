cmake_minimum_required(VERSION 3.16)
project(CrashRules LANGUAGES CXX)

add_library(CrashRules SHARED Assets/Plugins/CrashRules.cpp)
target_compile_features(CrashRules PRIVATE cxx_std_17)
set_target_properties(CrashRules PROPERTIES CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)
# Unity mantiene abierta la biblioteca mientras corre el editor. Instalar
# después de cerrarlo, no enlazar directamente sobre el archivo que usa.
install(TARGETS CrashRules RUNTIME DESTINATION Assets/Plugins/x86_64
                           LIBRARY DESTINATION Assets/Plugins/x86_64)
