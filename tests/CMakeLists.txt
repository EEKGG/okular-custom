cmake_minimum_required(VERSION 3.22)
project(okular_ink_width_test LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 20)
find_package(Qt6 REQUIRED COMPONENTS DBus PrintSupport Test Widgets)
find_package(KF6Parts REQUIRED)
find_package(KF6I18n REQUIRED)
find_package(KF6Archive REQUIRED)

add_executable(ink-width-test ink-width-test.cpp)
target_compile_definitions(ink-width-test PRIVATE HAVE_NEW_SIGNATURE_API=1 HAVE_AUTOMATIC_SIGNATURE_FONT_SIZE=1)
target_include_directories(ink-width-test PRIVATE "${OKULAR_SOURCE_DIR}" "${OKULAR_GENERATED_HEADERS}" "${OKULAR_GENERATED_HEADERS}/core")
target_link_libraries(ink-width-test PRIVATE Qt6::DBus Qt6::PrintSupport Qt6::Test Qt6::Widgets KF6::Parts KF6::I18n KF6::Archive
    "${OKULAR_PAYLOAD}/usr/lib64/qt6/plugins/kf6/parts/okularpart.so"
    "${OKULAR_PAYLOAD}/usr/lib64/libOkular6Core.so.4")
