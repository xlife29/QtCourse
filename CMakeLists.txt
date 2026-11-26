cmake_minimum_required(VERSION 3.21)
project(HospitalManagement LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
find_package(Qt6 6.7 REQUIRED COMPONENTS Widgets Sql)
qt_add_executable(HospitalManagement
    main.cpp
    databasemanager.cpp databasemanager.h
    loginwindow.cpp loginwindow.h loginwindow.ui
    mainwindow.cpp mainwindow.h
    patientmodel.h
)
target_link_libraries(HospitalManagement PRIVATE Qt6::Widgets Qt6::Sql)
add_executable(RegistrationDbCheck registration_db_check.cpp databasemanager.cpp databasemanager.h)
target_link_libraries(RegistrationDbCheck PRIVATE Qt6::Sql)
set_target_properties(RegistrationDbCheck PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
if(MSVC)
    target_compile_options(HospitalManagement PRIVATE /utf-8)
endif()

