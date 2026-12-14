# Demon de service morfGateway : execute la bibliotheque en tache de fond.
# Le binaire s'appelle « morfgateway » (comme l'unite systemd et /opt/morfgateway).
add_executable(morfgateway main.cpp)

target_link_libraries(morfgateway PRIVATE morfGateway::morfGateway Qt6::Core)

if(MSVC)
    target_compile_options(morfgateway PRIVATE /utf-8)
endif()

install(TARGETS morfgateway RUNTIME DESTINATION bin)
