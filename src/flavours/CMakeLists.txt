set(TARGET flavours)

file(GLOB SOURCES "*.cpp")
add_library(${TARGET} STATIC
    ${SOURCES}
)

target_link_libraries(${TARGET} PRIVATE
	util
	imgui
)


LINK_SRC(${TARGET})