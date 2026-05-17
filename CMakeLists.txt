cmake_minimum_required(VERSION 3.13)

project(wertbillboard LANGUAGES C CXX VERSION 1.0.0)

add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE
  src/test.cpp
)

target_compile_options(${PROJECT_NAME} PRIVATE -Wall)

# target_link_libraries( wertbillboard
#   fat
# )

ogc_create_dol(${PROJECT_NAME})

