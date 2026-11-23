cmake_minimum_required(VERSION 3.15)
project(PipeConnections LANGUAGES C CXX)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

set(ASSETS
  assets-cg/injerto90.png
  assets-cg/injerto_inclinado.png
)
fxconv_declare_assets(${ASSETS})

add_executable(pipe_connections src/main.cpp ${ASSETS})
set_property(TARGET pipe_connections PROPERTY CXX_STANDARD 11)
target_compile_options(pipe_connections PRIVATE
  -Wall -Wextra -Os -g -flto -fno-exceptions -fno-rtti)
target_link_libraries(pipe_connections Gint::Gint)

generate_g3a(TARGET pipe_connections OUTPUT "Pipe_Connections.g3a"
  NAME "Pipe Connections"
  ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)