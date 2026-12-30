find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(OVEN_TYPES_TOOL "${CMAKE_CURRENT_LIST_DIR}/generate_types.py")

# Registers the OVEN_COMPONENT and OVEN_SCRIPT classes found in the headers of the given directories.
# The tool runs at every build, so a new header needs no CMake reconfiguration.
function(oven_generate_types TARGET)
    set(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/${TARGET}.types.cpp")
    list(TRANSFORM ARGN PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/" OUTPUT_VARIABLE DIRECTORIES)

    # The linker may drop the static initializers of a static library: its Register<Target>Types must be called.
    set(OPTIONS "")
    get_target_property(TYPE ${TARGET} TYPE)
    if(NOT TYPE STREQUAL "STATIC_LIBRARY")
        set(OPTIONS --self-register)
    endif()

    add_custom_target(${TARGET}Types
        COMMAND ${Python3_EXECUTABLE} ${OVEN_TYPES_TOOL} ${TARGET} ${OUTPUT} ${DIRECTORIES} ${OPTIONS}
        BYPRODUCTS ${OUTPUT}
        VERBATIM
    )
    set_source_files_properties(${OUTPUT} PROPERTIES GENERATED TRUE)
    target_sources(${TARGET} PRIVATE ${OUTPUT})
    add_dependencies(${TARGET} ${TARGET}Types)
endfunction()
