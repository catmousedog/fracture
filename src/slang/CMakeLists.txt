set(TARGET slang)

file(GLOB SOURCES "*.cpp")
add_library(${TARGET} 
	${SOURCES}
)

target_link_libraries(${TARGET} PRIVATE
	slang::slang
	imgui
	flavours
	util
)

target_compile_definitions(${TARGET} PRIVATE SHADER_SOURCE_DIR="${PROJECT_SOURCE_DIR}/shaders")

LINK_SRC(${TARGET})