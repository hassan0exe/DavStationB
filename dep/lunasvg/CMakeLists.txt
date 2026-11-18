# lunasvg 2.4.1 (https://github.com/sammycage/lunasvg, tag v2.4.1, MIT)
# Built static, plus a small C interface (c_api/) used by imgui_freetype.cpp.

add_library(lunasvg STATIC
  include/lunasvg.h
  source/lunasvg.cpp
  source/element.cpp
  source/property.cpp
  source/parser.cpp
  source/layoutcontext.cpp
  source/canvas.cpp
  source/clippathelement.cpp
  source/defselement.cpp
  source/gelement.cpp
  source/geometryelement.cpp
  source/graphicselement.cpp
  source/maskelement.cpp
  source/markerelement.cpp
  source/paintelement.cpp
  source/stopelement.cpp
  source/styledelement.cpp
  source/styleelement.cpp
  source/svgelement.cpp
  source/symbolelement.cpp
  source/useelement.cpp
  3rdparty/plutovg/plutovg.c
  3rdparty/plutovg/plutovg-paint.c
  3rdparty/plutovg/plutovg-geometry.c
  3rdparty/plutovg/plutovg-blend.c
  3rdparty/plutovg/plutovg-rle.c
  3rdparty/plutovg/plutovg-dash.c
  3rdparty/plutovg/plutovg-ft-raster.c
  3rdparty/plutovg/plutovg-ft-stroker.c
  3rdparty/plutovg/plutovg-ft-math.c
  c_api/lunasvg_c.h
  c_api/lunasvg_c.cpp
)

target_compile_definitions(lunasvg PRIVATE LUNASVG_BUILD LUNASVG_BUILD_STATIC)
target_include_directories(lunasvg PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/source"
  "${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/plutovg"
)
target_include_directories(lunasvg PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/c_api"
)

add_library(lunasvg::lunasvg ALIAS lunasvg)
