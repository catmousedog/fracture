set(TARGET core)

file(GLOB SOURCES "*.cpp")
add_library(${TARGET} STATIC 
    ${SOURCES}
)

add_dependencies(${TARGET} shaders)

target_link_libraries(${TARGET} PRIVATE
	flavours
	backend
	render
	window
)

target_compile_definitions(${TARGET} PRIVATE SHADER_SOURCE_DIR="${PROJECT_SOURCE_DIR}/shaders")

LINK_SRC(${TARGET})