add_executable(qt_notes
    main.cpp
    notes_window.cpp
    notes_window.h
)
target_link_libraries(qt_notes PRIVATE Qt6::Widgets)
set_target_properties(qt_notes PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)
