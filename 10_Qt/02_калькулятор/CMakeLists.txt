add_executable(qt_calculator
    main.cpp
    calculator_window.cpp
    calculator_window.h
)
target_link_libraries(qt_calculator PRIVATE Qt6::Widgets)
set_target_properties(qt_calculator PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)
