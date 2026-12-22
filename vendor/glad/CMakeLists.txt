# @Raddos copyright
#
# Ocekuje generisane GLAD fajlove na ovim mestima:
#   vendor/glad/include/glad/glad.h
#   vendor/glad/include/KHR/khrplatform.h
#   vendor/glad/src/glad.c
# Uputstvo za generisanje je u README.md u ovom folderu.

add_library(glad STATIC
    src/glad.c
)

target_include_directories(glad PUBLIC include)

if(UNIX)
    target_link_libraries(glad PUBLIC dl)
endif()
