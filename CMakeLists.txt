# @Raddos copyright
cmake_minimum_required(VERSION 3.21)
project(ShadowMappingThesis LANGUAGES CXX C)

# C++20 je ukljucen samo zbog par sitnica (npr. designated initializers u
# Scene.cpp). Ostatak koda je pisan u duhu C++17 i ne oslanja se na
# koncepte, module ni ranges.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
    add_compile_options(/W4 /permissive-)
endif()

# FetchContent pokrece generisane skripte kroz cmd.exe, a cmd.exe ne zna
# da obradi '&' u putanji. Projekat se kod mene nalazi u folderu
# "...Primenjen Istrazivacki Rad & Master Rad...", pa umesto da selim
# ceo projekat, samo preusmeravam preuzete zavisnosti na kratku, cistu
# putanju van projekta. Mora da stoji pre FetchDependencies.cmake.
set(FETCHCONTENT_BASE_DIR "C:/deps-cache/ShadowMappingThesis" CACHE PATH "" FORCE)

include(cmake/FetchDependencies.cmake)

# GLAD je rucno dodat u repozitorijum - vidi vendor/glad/README.md
add_subdirectory(vendor/glad)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS src/*.h)

add_executable(ShadowThesis ${SOURCES} ${HEADERS})

target_include_directories(ShadowThesis PRIVATE src)

target_link_libraries(ShadowThesis PRIVATE
    glfw
    glad
    glm::glm
    imgui
    stb_image
    assimp
)

# Apsolutna putanja do assets foldera, da bi sejderi i modeli bili nadjeni
# bez obzira odakle se program pokrece.
target_compile_definitions(ShadowThesis PRIVATE
    ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets/"
)

# Kopira assets pored izvrsnog fajla posle svakog build-a (zgodno kad se
# program pokrece direktno iz build foldera).
add_custom_command(TARGET ShadowThesis POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:ShadowThesis>/assets
)
