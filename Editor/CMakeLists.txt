project(FlyWhaleEditor)

# Recursively grab all source files (matches Premake's behavior)
file(GLOB_RECURSE EDITOR_SRC "src/*.cpp" "src/*.h")

# Create the Editor Executable
add_executable(FlyWhaleEditor ${EDITOR_SRC})

# Tell the Editor where its own headers are
target_include_directories(FlyWhaleEditor PRIVATE "src")

# Link the Editor against the FlyWhale Engine
# This automatically brings in the Engine's includes, plus GLFW, Glad, ImGui, etc.
target_link_libraries(FlyWhaleEditor PRIVATE FlyWhale)

# Copy assets on every editor build so newly added shaders are deployed even
# when the executable itself does not need to be relinked.
set(EDITOR_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")
set_target_properties(FlyWhaleEditor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${EDITOR_RUNTIME_DIR}"
)

add_custom_target(FlyWhaleEditorAssets
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/Sandbox/assets"
        "${EDITOR_RUNTIME_DIR}/assets"
)
add_dependencies(FlyWhaleEditor FlyWhaleEditorAssets)

foreach(SLANG_LIB ${FW_SLANG_RUNTIME_LIBS})
    if(EXISTS "${SLANG_LIB}")
        add_custom_command(TARGET FlyWhaleEditor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SLANG_LIB}"
                "$<TARGET_FILE_DIR:FlyWhaleEditor>"
        )
    endif()
endforeach()

# Run from the executable directory where the copied assets live
set_property(TARGET FlyWhaleEditor PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:FlyWhaleEditor>")