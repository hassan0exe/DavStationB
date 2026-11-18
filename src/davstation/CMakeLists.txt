add_executable(davstation
  davstation_host.cpp
  davstation_host.h
  davstation_main.cpp
)

target_link_libraries(davstation PRIVATE core util common scmversion SDL3::SDL3)

add_core_resources(davstation)
